
#include "LinuxControlPanel.h"

#ifdef __linux__

#include <X11/Xutil.h>

#include <string>

LinuxControlPanel::~LinuxControlPanel()
{
    Destroy();
}

bool LinuxControlPanel::Create(Display* display)
{
    if (display == nullptr)
        return false;

    Destroy();

    display_ = display;

    const int screen = DefaultScreen(display_);
    const Window root = RootWindow(display_, screen);

    window_ = XCreateSimpleWindow(
        display_,
        root,
        40,
        80,
        static_cast<unsigned int>(width_),
        static_cast<unsigned int>(height_),
        1,
        BlackPixel(display_, screen),
        WhitePixel(display_, screen)
    );

    if (window_ == 0)
    {
        display_ = nullptr;
        return false;
    }

    XStoreName(
        display_,
        window_,
        "ChristmasDesktop"
    );

    XSelectInput(
        display_,
        window_,
        ExposureMask |
        ButtonPressMask |
        StructureNotifyMask
    );

    wmDeleteWindow_ =
        XInternAtom(display_, "WM_DELETE_WINDOW", False);

    XSetWMProtocols(
        display_,
        window_,
        &wmDeleteWindow_,
        1
    );

    graphicsContext_ = XCreateGC(
        display_,
        window_,
        0,
        nullptr
    );

    if (graphicsContext_ == nullptr)
    {
        Destroy();
        return false;
    }

    XMapRaised(display_, window_);
    XFlush(display_);

    created_ = true;
    return true;
}

void LinuxControlPanel::HandleEvent(
    const XEvent& event,
    bool& running)
{
    if (!created_ || event.xany.window != window_)
        return;

    if (event.type == Expose)
    {
        if (event.xexpose.count == 0)
            Draw();

        return;
    }

    if (event.type == ClientMessage &&
        static_cast<Atom>(event.xclient.data.l[0]) ==
        wmDeleteWindow_)
    {
        running = false;
        return;
    }

    if (event.type == ButtonPress)
    {
        const int x = event.xbutton.x;
        const int y = event.xbutton.y;

        // Exit button.
        if (x >= 20 && x <= 340 &&
            y >= 155 && y <= 195)
        {
            running = false;
        }
    }
}

void LinuxControlPanel::Draw()
{
    if (!created_ || display_ == nullptr ||
        window_ == 0 || graphicsContext_ == nullptr)
    {
        return;
    }

    const int screen = DefaultScreen(display_);

    XSetForeground(
        display_,
        graphicsContext_,
        WhitePixel(display_, screen)
    );

    XFillRectangle(
        display_,
        window_,
        graphicsContext_,
        0,
        0,
        static_cast<unsigned int>(width_),
        static_cast<unsigned int>(height_)
    );

    XSetForeground(
        display_,
        graphicsContext_,
        BlackPixel(display_, screen)
    );

    XDrawString(
        display_,
        window_,
        graphicsContext_,
        20,
        35,
        "ChristmasDesktop",
        16
    );

    XDrawString(
        display_,
        window_,
        graphicsContext_,
        20,
        75,
        "Linux control panel",
        19
    );

    XDrawString(
        display_,
        window_,
        graphicsContext_,
        20,
        105,
        "Effects controls will be added next.",
        36
    );

    XDrawRectangle(
        display_,
        window_,
        graphicsContext_,
        20,
        155,
        320,
        40
    );

    XDrawString(
        display_,
        window_,
        graphicsContext_,
        145,
        180,
        "Exit",
        4
    );

    XFlush(display_);
}

Window LinuxControlPanel::GetWindow() const
{
    return window_;
}

void LinuxControlPanel::Destroy()
{
    if (display_ != nullptr)
    {
        if (graphicsContext_ != nullptr)
        {
            XFreeGC(display_, graphicsContext_);
            graphicsContext_ = nullptr;
        }

        if (window_ != 0)
        {
            XDestroyWindow(display_, window_);
            window_ = 0;
        }

        XFlush(display_);
    }

    display_ = nullptr;
    wmDeleteWindow_ = None;
    created_ = false;
}

#endif
