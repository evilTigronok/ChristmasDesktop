
#include "LinuxSurfaceProvider.h"

#ifdef __linux__

#include <X11/Xatom.h>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace
{
    constexpr int MIN_SURFACE_WIDTH = 100;
    constexpr int MIN_SURFACE_Y = 8;

    bool GetCardinalProperty(
        Display* display,
        Window window,
        Atom property,
        std::vector<unsigned long>& values)
    {
        values.clear();

        Atom actualType = None;
        int actualFormat = 0;
        unsigned long itemCount = 0;
        unsigned long bytesAfter = 0;
        unsigned char* data = nullptr;

        const int result = XGetWindowProperty(
            display,
            window,
            property,
            0,
            32,
            False,
            XA_CARDINAL,
            &actualType,
            &actualFormat,
            &itemCount,
            &bytesAfter,
            &data
        );

        if (result != Success || data == nullptr)
            return false;

        const bool valid =
            actualType == XA_CARDINAL &&
            actualFormat == 32 &&
            itemCount > 0;

        if (valid)
        {
            const auto* raw =
                reinterpret_cast<unsigned long*>(data);

            values.assign(raw, raw + itemCount);
        }

        XFree(data);
        return valid;
    }

    bool GetFrameExtents(
        Display* display,
        Window window,
        int& left,
        int& right,
        int& top,
        int& bottom)
    {
        left = 0;
        right = 0;
        top = 0;
        bottom = 0;

        const Atom property =
            XInternAtom(display, "_NET_FRAME_EXTENTS", False);

        if (property == None)
            return false;

        std::vector<unsigned long> extents;

        if (!GetCardinalProperty(
            display,
            window,
            property,
            extents))
        {
            return false;
        }

        if (extents.size() < 4)
            return false;

        left = static_cast<int>(extents[0]);
        right = static_cast<int>(extents[1]);
        top = static_cast<int>(extents[2]);
        bottom = static_cast<int>(extents[3]);

        return true;
    }

    bool GetAtomProperty(
        Display* display,
        Window window,
        Atom property,
        std::vector<unsigned long>& values)
    {
        values.clear();

        Atom actualType = None;
        int actualFormat = 0;
        unsigned long itemCount = 0;
        unsigned long bytesAfter = 0;
        unsigned char* data = nullptr;

        const int result = XGetWindowProperty(
            display,
            window,
            property,
            0,
            32,
            False,
            XA_ATOM,
            &actualType,
            &actualFormat,
            &itemCount,
            &bytesAfter,
            &data
        );

        if (result != Success || data == nullptr)
            return false;

        const bool valid =
            actualType == XA_ATOM &&
            actualFormat == 32;

        if (valid && itemCount > 0)
        {
            const auto* raw =
                reinterpret_cast<unsigned long*>(data);

            values.assign(raw, raw + itemCount);
        }

        XFree(data);
        return valid;
    }


    bool IsWindowType(
        Display* display,
        Window window,
        Atom requestedType)
    {
        const Atom property =
            XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);

        if (property == None)
            return false;

        std::vector<unsigned long> types;

        if (!GetAtomProperty(display, window, property, types))
            return false;

        return std::find(
            types.begin(),
            types.end(),
            static_cast<unsigned long>(requestedType)
        ) != types.end();
    }

    bool IsWindowHidden(Display* display, Window window)
    {
        const Atom stateProperty =
            XInternAtom(display, "_NET_WM_STATE", False);

        const Atom hiddenState =
            XInternAtom(display, "_NET_WM_STATE_HIDDEN", False);

        if (stateProperty == None || hiddenState == None)
            return false;

        std::vector<unsigned long> states;

        if (!GetAtomProperty(
            display, window, stateProperty, states))
        {
            return false;
        }

        return std::find(
            states.begin(),
            states.end(),
            static_cast<unsigned long>(hiddenState)
        ) != states.end();
    }

    struct BottomDockInfo
    {
        bool found = false;
        int top = 0;
        int left = 0;
        int right = 0;
        unsigned long strut = 0;
    };

    BottomDockInfo GetBottomDockInfo(
        Display* display,
        Window window,
        int screenWidth,
        int screenHeight)
    {
        BottomDockInfo result{};

        const Atom dockType =
            XInternAtom(display, "_NET_WM_WINDOW_TYPE_DOCK", False);

        if (dockType == None ||
            !IsWindowType(display, window, dockType))
        {
            return result;
        }

        std::vector<unsigned long> strut;

        const Atom partialProperty =
            XInternAtom(display, "_NET_WM_STRUT_PARTIAL", False);

        const Atom strutProperty =
            XInternAtom(display, "_NET_WM_STRUT", False);

        if (partialProperty != None)
        {
            GetCardinalProperty(
                display, window, partialProperty, strut);
        }

        // _NET_WM_STRUT_PARTIAL contains 12 values.
        if (strut.size() >= 12)
        {
            result.strut = strut[3];

            if (result.strut == 0)
                return result;

            result.left = static_cast<int>(strut[10]);
            result.right = static_cast<int>(strut[11]);
        }
        else
        {
            // Fall back to the four-value _NET_WM_STRUT property.
            strut.clear();

            if (strutProperty == None ||
                !GetCardinalProperty(
                    display, window, strutProperty, strut) ||
                strut.size() < 4)
            {
                return result;
            }

            result.strut = strut[3];
            result.left = 0;
            result.right = screenWidth - 1;
        }

        if (result.strut == 0 ||
            result.strut > static_cast<unsigned long>(screenHeight))
        {
            return result;
        }

        result.top =
            screenHeight - static_cast<int>(result.strut);

        result.left = std::clamp(result.left, 0, screenWidth - 1);
        result.right = std::clamp(result.right, 0, screenWidth - 1);

        if (result.left > result.right)
            return BottomDockInfo{};

        result.found = true;
        return result;
    }
}

LinuxSurfaceProvider::LinuxSurfaceProvider(
    Display* display,
    Window overlayWindow)
    : display_(display),
    overlayWindow_(overlayWindow)
{
    if (display_ != nullptr)
        rootWindow_ = DefaultRootWindow(display_);
}

void LinuxSurfaceProvider::DetectSurfaces(
    std::vector<SurfaceInfo>& surfaces)
{
    surfaces.clear();

    if (display_ == nullptr || rootWindow_ == 0)
        return;

    const int screenWidth =
        DisplayWidth(display_, DefaultScreen(display_));

    const int screenHeight =
        DisplayHeight(display_, DefaultScreen(display_));

    if (screenWidth <= 0 || screenHeight <= 0)
        return;

    Window rootReturn = 0;
    Window parentReturn = 0;
    Window* children = nullptr;
    unsigned int childCount = 0;

    if (!XQueryTree(
        display_,
        rootWindow_,
        &rootReturn,
        &parentReturn,
        &children,
        &childCount))
    {
        return;
    }

    BottomDockInfo bottomDock{};

    // First pass: find a bottom dock and its reserved screen area.
    for (unsigned int i = 0; i < childCount; ++i)
    {
        const Window window = children[i];

        if (window == overlayWindow_)
            continue;

        XWindowAttributes attributes{};

        if (!XGetWindowAttributes(display_, window, &attributes))
            continue;

        if (attributes.map_state != IsViewable ||
            IsWindowHidden(display_, window))
        {
            continue;
        }

        const BottomDockInfo dock = GetBottomDockInfo(
            display_, window, screenWidth, screenHeight);

        if (dock.found)
        {
            bottomDock = dock;
            break;
        }
    }

    // Desktop surface. ID 0 is reserved for the desktop.
    int desktopY = screenHeight - 1;

    // Move the desktop surface above a full-width bottom panel.
    if (bottomDock.found &&
        bottomDock.left == 0 &&
        bottomDock.right >= screenWidth - 1)
    {
        desktopY = std::max(0, bottomDock.top - 1);
    }

    surfaces.push_back({
        0,
        0,
        screenWidth - 1,
        desktopY,
        true
        });

    // Second pass: collect visible top-level window surfaces.
    for (unsigned int i = 0; i < childCount; ++i)
    {
        const Window window = children[i];

        if (window == overlayWindow_)
            continue;

        XWindowAttributes attributes{};

        if (!XGetWindowAttributes(display_, window, &attributes))
            continue;

        if (attributes.map_state != IsViewable ||
            attributes.width < MIN_SURFACE_WIDTH ||
            attributes.height <= 0 ||
            IsWindowHidden(display_, window))
        {
            continue;
        }

        const Atom desktopType =
            XInternAtom(display_, "_NET_WM_WINDOW_TYPE_DESKTOP", False);

        if (desktopType != None &&
            IsWindowType(display_, window, desktopType))
        {
            continue;
        }

        int screenX = 0;
        int screenY = 0;
        Window child = 0;

        if (!XTranslateCoordinates(
            display_,
            window,
            rootWindow_,
            0,
            0,
            &screenX,
            &screenY,
            &child))
        {
            continue;
        }

        // Read the outer frame extents provided by the window manager.
        int frameLeft = 0;
        int frameRight = 0;
        int frameTop = 0;
        int frameBottom = 0;

        GetFrameExtents(
            display_,
            window,
            frameLeft,
            frameRight,
            frameTop,
            frameBottom
        );

        // Convert client-area coordinates into outer-frame coordinates.
        const int frameX = screenX - frameLeft;
        const int frameY = screenY - frameTop;

        const int frameWidth =
            attributes.width + frameLeft + frameRight;

        const int frameHeight =
            attributes.height + frameTop + frameBottom;

        const int left = std::max(0, frameX);

        const int right = std::min(
            screenWidth - 1,
            frameX + frameWidth - 1
        );

        const int top = frameY;

        if (right - left + 1 < MIN_SURFACE_WIDTH ||
            frameHeight <= 0 ||
            top < MIN_SURFACE_Y ||
            top >= screenHeight)
        {
            continue;
        }

        const BottomDockInfo dock = GetBottomDockInfo(
            display_, window, screenWidth, screenHeight);

        // Only accept docks that reserve space at the bottom.
        if (IsWindowType(
            display_,
            window,
            XInternAtom(
                display_,
                "_NET_WM_WINDOW_TYPE_DOCK",
                False)) &&
            !dock.found)
        {
            continue;
        }

        surfaces.push_back({
            static_cast<SurfaceId>(window),
            left,
            right,
            top,
            true
            });
    }

    if (children != nullptr)
        XFree(children);
}

#endif
