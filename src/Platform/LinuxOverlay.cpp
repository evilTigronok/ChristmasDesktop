#include "LinuxOverlay.h"

#ifdef __linux__

#include <X11/extensions/Xrender.h>
#include <X11/extensions/shape.h>

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
    constexpr unsigned int CHANNEL_MASK = 0xFFu;

    bool IsEightBitChannel(short shift, short mask)
    {
        return shift >= 0 && shift <= 24 &&
               static_cast<unsigned int>(mask) == CHANNEL_MASK;
    }

    unsigned int Premultiply(unsigned int channel, unsigned int alpha)
    {
        return (channel * alpha + 127u) / 255u;
    }
}

LinuxOverlay::~LinuxOverlay()
{
    Destroy();
}

bool LinuxOverlay::Create()
{
    if (display_ != nullptr)
        Destroy();

    display_ = XOpenDisplay(nullptr);

    if (display_ == nullptr)
    {
        std::cerr << "Cannot open X11 display.\n";
        return false;
    }

    screen_ = DefaultScreen(display_);
    width_ = DisplayWidth(display_, screen_);
    height_ = DisplayHeight(display_, screen_);

    if (width_ <= 0 || height_ <= 0 || width_ > std::numeric_limits<int>::max() / 4)
    {
        std::cerr << "Invalid X11 screen dimensions.\n";
        Destroy();
        return false;
    }

    XVisualInfo templateInfo{};
    templateInfo.screen = screen_;
    templateInfo.depth = 32;
    templateInfo.c_class = TrueColor;

    int visualCount = 0;
    XVisualInfo* visuals = XGetVisualInfo(
        display_,
        VisualScreenMask | VisualDepthMask | VisualClassMask,
        &templateInfo,
        &visualCount
    );

    if (visuals == nullptr)
    {
        std::cerr << "No 32-bit TrueColor X11 visual found.\n";
        Destroy();
        return false;
    }

    XVisualInfo selectedVisual{};
    XRenderPictFormat* selectedFormat = nullptr;

    for (int i = 0; i < visualCount; ++i)
    {
        XRenderPictFormat* format =
            XRenderFindVisualFormat(display_, visuals[i].visual);

        if (format == nullptr ||
            format->type != PictTypeDirect ||
            !IsEightBitChannel(format->direct.red, format->direct.redMask) ||
            !IsEightBitChannel(format->direct.green, format->direct.greenMask) ||
            !IsEightBitChannel(format->direct.blue, format->direct.blueMask) ||
            !IsEightBitChannel(format->direct.alpha, format->direct.alphaMask))
        {
            continue;
        }

        const unsigned long redMask = 0xFFul << format->direct.red;
        const unsigned long greenMask = 0xFFul << format->direct.green;
        const unsigned long blueMask = 0xFFul << format->direct.blue;
        const unsigned long alphaMask = 0xFFul << format->direct.alpha;

        if (redMask != visuals[i].red_mask ||
            greenMask != visuals[i].green_mask ||
            blueMask != visuals[i].blue_mask ||
            (redMask & greenMask) != 0 ||
            (redMask & blueMask) != 0 ||
            (greenMask & blueMask) != 0 ||
            (alphaMask & (redMask | greenMask | blueMask)) != 0)
        {
            continue;
        }

        selectedVisual = visuals[i];
        selectedFormat = format;
        break;
    }

    XFree(visuals);

    if (selectedFormat == nullptr)
    {
        std::cerr << "No compatible 32-bit ARGB TrueColor visual found.\n";
        Destroy();
        return false;
    }

    visual_ = selectedVisual.visual;
    redShift_ = selectedFormat->direct.red;
    greenShift_ = selectedFormat->direct.green;
    blueShift_ = selectedFormat->direct.blue;
    alphaShift_ = selectedFormat->direct.alpha;

    colormap_ = XCreateColormap(
        display_,
        RootWindow(display_, screen_),
        visual_,
        AllocNone
    );

    if (colormap_ == 0)
    {
        std::cerr << "Failed to create X11 colormap.\n";
        Destroy();
        return false;
    }

    XSetWindowAttributes attributes{};
    attributes.colormap = colormap_;
    attributes.border_pixel = 0;
    attributes.background_pixel = 0;
    attributes.override_redirect = True;
    attributes.event_mask = StructureNotifyMask;

    window_ = XCreateWindow(
        display_,
        RootWindow(display_, screen_),
        0,
        0,
        static_cast<unsigned int>(width_),
        static_cast<unsigned int>(height_),
        0,
        selectedVisual.depth,
        InputOutput,
        visual_,
        CWColormap | CWBorderPixel | CWBackPixel |
            CWOverrideRedirect | CWEventMask,
        &attributes
    );

    if (window_ == 0)
    {
        std::cerr << "Failed to create X11 overlay window.\n";
        Destroy();
        return false;
    }

    int shapeEvent = 0;
    int shapeError = 0;
    int shapeMajor = 0;
    int shapeMinor = 0;

    if (!XShapeQueryExtension(display_, &shapeEvent, &shapeError) ||
        !XShapeQueryVersion(display_, &shapeMajor, &shapeMinor) ||
        shapeMajor < 1 || (shapeMajor == 1 && shapeMinor < 1))
    {
        std::cerr << "XShape input regions are unavailable.\n";
        Destroy();
        return false;
    }

    // Empty input region makes the overlay click-through.
    XShapeCombineRectangles(
        display_, window_, ShapeInput,
        0, 0, nullptr, 0, ShapeSet, Unsorted
    );

    image_ = XCreateImage(
        display_,
        visual_,
        static_cast<unsigned int>(selectedVisual.depth),
        ZPixmap,
        0,
        nullptr,
        static_cast<unsigned int>(width_),
        static_cast<unsigned int>(height_),
        32,
        0
    );

    if (image_ == nullptr)
    {
        std::cerr << "Failed to create X11 image.\n";
        Destroy();
        return false;
    }

    if (image_->bits_per_pixel != 32 ||
        (image_->byte_order != LSBFirst && image_->byte_order != MSBFirst) ||
        image_->bytes_per_line < width_ * 4)
    {
        std::cerr << "Unsupported X11 image pixel layout.\n";
        Destroy();
        return false;
    }

    if (image_->bytes_per_line <= 0 ||
        static_cast<std::size_t>(image_->bytes_per_line) >
            std::numeric_limits<std::size_t>::max() /
                static_cast<std::size_t>(height_))
    {
        std::cerr << "Invalid X11 image buffer size.\n";
        Destroy();
        return false;
    }

    const std::size_t imageSize =
        static_cast<std::size_t>(image_->bytes_per_line) *
        static_cast<std::size_t>(height_);

    image_->data = static_cast<char*>(std::calloc(1, imageSize));

    if (image_->data == nullptr)
    {
        std::cerr << "Failed to allocate X11 image buffer.\n";
        Destroy();
        return false;
    }

    graphicsContext_ = XCreateGC(display_, window_, 0, nullptr);

    if (graphicsContext_ == nullptr)
    {
        std::cerr << "Failed to create X11 graphics context.\n";
        Destroy();
        return false;
    }

    XMapRaised(display_, window_);
    XFlush(display_);
    return true;
}

void LinuxOverlay::Show()
{
    if (display_ == nullptr || window_ == 0)
        return;

    XMapRaised(display_, window_);
    XFlush(display_);
}

void LinuxOverlay::Hide()
{
    if (display_ == nullptr || window_ == 0)
        return;

    XUnmapWindow(display_, window_);
    XFlush(display_);
}

void LinuxOverlay::Render(const void* pixels)
{
    if (display_ == nullptr || window_ == 0 ||
        image_ == nullptr || pixels == nullptr)
    {
        return;
    }

    const auto* source = static_cast<const std::uint8_t*>(pixels);
    auto* destination = reinterpret_cast<std::uint8_t*>(image_->data);

    for (int y = 0; y < height_; ++y)
    {
        const std::size_t sourceRow =
            static_cast<std::size_t>(y) *
            static_cast<std::size_t>(width_) * 4u;
        const std::size_t destinationRow =
            static_cast<std::size_t>(y) *
            static_cast<std::size_t>(image_->bytes_per_line);

        for (int x = 0; x < width_; ++x)
        {
            const std::size_t src = sourceRow +
                static_cast<std::size_t>(x) * 4u;
            const std::size_t dst = destinationRow +
                static_cast<std::size_t>(x) * 4u;

            // Renderer buffer layout: B, G, R, A.
            const unsigned int blue = source[src + 0];
            const unsigned int green = source[src + 1];
            const unsigned int red = source[src + 2];
            const unsigned int alpha = source[src + 3];

            // XRender ARGB visuals expect premultiplied color channels.
            const std::uint32_t pixel =
                (Premultiply(red, alpha) << redShift_) |
                (Premultiply(green, alpha) << greenShift_) |
                (Premultiply(blue, alpha) << blueShift_) |
                (alpha << alphaShift_);

            if (image_->byte_order == LSBFirst)
            {
                destination[dst + 0] = static_cast<std::uint8_t>(pixel);
                destination[dst + 1] = static_cast<std::uint8_t>(pixel >> 8);
                destination[dst + 2] = static_cast<std::uint8_t>(pixel >> 16);
                destination[dst + 3] = static_cast<std::uint8_t>(pixel >> 24);
            }
            else
            {
                destination[dst + 0] = static_cast<std::uint8_t>(pixel >> 24);
                destination[dst + 1] = static_cast<std::uint8_t>(pixel >> 16);
                destination[dst + 2] = static_cast<std::uint8_t>(pixel >> 8);
                destination[dst + 3] = static_cast<std::uint8_t>(pixel);
            }
        }
    }

    XPutImage(
        display_, window_, graphicsContext_, image_,
        0, 0, 0, 0,
        static_cast<unsigned int>(width_),
        static_cast<unsigned int>(height_)
    );

    XFlush(display_);
}

int LinuxOverlay::GetWidth() const
{
    return width_;
}

int LinuxOverlay::GetHeight() const
{
    return height_;
}

Display* LinuxOverlay::GetDisplay() const
{
    return display_;
}
Window LinuxOverlay::GetWindow() const
{
    return window_;
}

void LinuxOverlay::Destroy()
{
    if (display_ != nullptr)
    {
        if (graphicsContext_ != nullptr)
        {
            XFreeGC(display_, graphicsContext_);
            graphicsContext_ = nullptr;
        }

        if (image_ != nullptr)
        {
            XDestroyImage(image_);
            image_ = nullptr;
        }

        if (window_ != 0)
        {
            XDestroyWindow(display_, window_);
            window_ = 0;
        }

        if (colormap_ != 0)
        {
            XFreeColormap(display_, colormap_);
            colormap_ = 0;
        }

        XCloseDisplay(display_);
        display_ = nullptr;
    }

    visual_ = nullptr;
    redShift_ = 0;
    greenShift_ = 0;
    blueShift_ = 0;
    alphaShift_ = 0;
    screen_ = 0;
    width_ = 0;
    height_ = 0;
}

#endif
