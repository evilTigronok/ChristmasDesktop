
#include "LinuxCharacterEditor.h"

#ifdef __linux__

#include "Renderer/Renderer.h"

#include <algorithm>
#include <string>
#include <unordered_map>
#include <cstdint>

namespace
{
    constexpr int WINDOW_WIDTH = 520;
    constexpr int WINDOW_HEIGHT = 620;

    constexpr int CANVAS_X = 20;
    constexpr int CANVAS_Y = 20;
    constexpr int PIXEL_SIZE = 7;

    constexpr int CANVAS_WIDTH = 64;
    constexpr int CANVAS_HEIGHT = 64;
    std::unordered_map<unsigned int, unsigned long> colorCache;

    unsigned long GetColor(
        Display* display,
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b)
    {
        const unsigned int key =
            (static_cast<unsigned int>(r) << 16) |
            (static_cast<unsigned int>(g) << 8) |
            static_cast<unsigned int>(b);

        const auto it = colorCache.find(key);

        if (it != colorCache.end())
            return it->second;

        XColor color{};

        color.red = static_cast<unsigned short>(r * 257);
        color.green = static_cast<unsigned short>(g * 257);
        color.blue = static_cast<unsigned short>(b * 257);
        color.flags = DoRed | DoGreen | DoBlue;

        const int screen = DefaultScreen(display);

        if (!XAllocColor(
            display,
            DefaultColormap(display, screen),
            &color))
        {
            return BlackPixel(display, screen);
        }

        colorCache[key] = color.pixel;

        return color.pixel;
    }
}

LinuxCharacterEditor::~LinuxCharacterEditor()
{
    Destroy();
}

bool LinuxCharacterEditor::Create(
    Display* display,
    Renderer& renderer)
{
    if (display == nullptr)
        return false;

    Destroy();

    display_ = display;
    renderer_ = &renderer;

    window_ = XCreateSimpleWindow(
        display_,
        DefaultRootWindow(display_),
        100,
        100,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        1,
        BlackPixel(display_, DefaultScreen(display_)),
        WhitePixel(display_, DefaultScreen(display_))
    );

    if (window_ == 0)
    {
        display_ = nullptr;
        renderer_ = nullptr;
        return false;
    }

    XStoreName(
        display_,
        window_,
        "ChristmasDesktop - Character Editor"
    );

    XSelectInput(
        display_,
        window_,
        ExposureMask |
        ButtonPressMask |
        ButtonReleaseMask |
        Button1MotionMask |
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

    const auto& currentPixels = renderer.GetCharacterPixels();

    if (currentPixels.size() ==
        static_cast<std::size_t>(
            CANVAS_WIDTH * CANVAS_HEIGHT * 4))
    {
        pixels_ = currentPixels;
    }
    else
    {
        pixels_.assign(
            CANVAS_WIDTH * CANVAS_HEIGHT * 4,
            0
        );
    }

    created_ = true;

    return true;
}

void LinuxCharacterEditor::Show()
{
    if (!created_)
        return;

    XMapRaised(display_, window_);
    XClearWindow(display_, window_);
    XFlush(display_);
}

void LinuxCharacterEditor::Destroy()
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
    renderer_ = nullptr;

    created_ = false;
    drawing_ = false;
}

Window LinuxCharacterEditor::GetWindow() const
{
    return window_;
}

void LinuxCharacterEditor::HandleEvent(const XEvent& event)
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
        ApplyAndClose();
        return;
    }

    if (event.type == ButtonRelease)
    {
        drawing_ = false;
        return;
    }

    if (event.type == MotionNotify && drawing_)
    {
        PaintAt(
            event.xmotion.x,
            event.xmotion.y
        );

        DrawCanvas();
        XFlush(display_);
        return;
    }

    if (event.type != ButtonPress)
        return;

    const int x = event.xbutton.x;
    const int y = event.xbutton.y;

    if (x >= CANVAS_X &&
        x < CANVAS_X + CANVAS_WIDTH * PIXEL_SIZE &&
        y >= CANVAS_Y &&
        y < CANVAS_Y + CANVAS_HEIGHT * PIXEL_SIZE)
    {
        drawing_ = true;
        PaintAt(x, y);
        DrawCanvas();
        XFlush(display_);
        return;
    }

    // Pencil
    if (x >= 20 && x <= 115 &&
        y >= 480 && y <= 515)
    {
        SetTool(0);
    }

    // Eraser
    else if (x >= 125 && x <= 220 &&
        y >= 480 && y <= 515)
    {
        SetTool(1);
    }

    // Clear
    else if (x >= 230 && x <= 325 &&
        y >= 480 && y <= 515)
    {
        ClearCanvas();
    }

    // Done
    else if (x >= 335 && x <= 500 &&
        y >= 480 && y <= 515)
    {
        ApplyAndClose();
        return;
    }

    // Color palette
    else if (y >= 545 && y <= 585)
    {
        const int colors[] = {
            0, 1, 2, 3, 4, 5, 6
        };

        const int paletteX = 25;
        const int paletteSize = 42;
        const int paletteGap = 18;

        for (int color : colors)
        {
            const int left =
                paletteX + color * (paletteSize + paletteGap);

            if (x >= left && x <= left + paletteSize)
            {
                switch (color)
                {
                case 0:
                    SetColor(255, 255, 255);
                    break;

                case 1:
                    SetColor(255, 0, 0);
                    break;

                case 2:
                    SetColor(0, 255, 0);
                    break;

                case 3:
                    SetColor(255, 255, 0);
                    break;

                case 4:
                    SetColor(0, 0, 255);
                    break;

                case 5:
                    SetColor(139, 69, 19);
                    break;

                case 6:
                    SetColor(0, 0, 0);
                    break;
                }

                break;
            }
        }
    }

    Draw();
    XFlush(display_);
}

void LinuxCharacterEditor::Draw()
{
    if (!created_ || display_ == nullptr)
        return;

    DrawCanvas();
    DrawControls();

    XFlush(display_);
}

void LinuxCharacterEditor::DrawCanvas()
{
    if (!created_ || graphicsContext_ == nullptr)
        return;

    const unsigned long background =
        GetColor(display_, 50, 50, 50);

    XSetForeground(
        display_,
        graphicsContext_,
        background
    );

    XFillRectangle(
        display_,
        window_,
        graphicsContext_,
        CANVAS_X,
        CANVAS_Y,
        CANVAS_WIDTH * PIXEL_SIZE,
        CANVAS_HEIGHT * PIXEL_SIZE
    );

    for (int y = 0; y < CANVAS_HEIGHT; ++y)
    {
        for (int x = 0; x < CANVAS_WIDTH; ++x)
        {
            const std::size_t index =
                (
                    static_cast<std::size_t>(y) *
                    CANVAS_WIDTH +
                    x
                    ) * 4;

            const std::uint8_t b = pixels_[index + 0];
            const std::uint8_t g = pixels_[index + 1];
            const std::uint8_t r = pixels_[index + 2];
            const std::uint8_t a = pixels_[index + 3];

            if (a == 0)
                continue;

            XSetForeground(
                display_,
                graphicsContext_,
                GetColor(display_, r, g, b)
            );

            XFillRectangle(
                display_,
                window_,
                graphicsContext_,
                CANVAS_X + x * PIXEL_SIZE,
                CANVAS_Y + y * PIXEL_SIZE,
                PIXEL_SIZE,
                PIXEL_SIZE
            );
        }
    }

    XSetForeground(
        display_,
        graphicsContext_,
        BlackPixel(display_, DefaultScreen(display_))
    );

    XDrawRectangle(
        display_,
        window_,
        graphicsContext_,
        CANVAS_X,
        CANVAS_Y,
        CANVAS_WIDTH * PIXEL_SIZE,
        CANVAS_HEIGHT * PIXEL_SIZE
    );
}

void LinuxCharacterEditor::DrawControls()
{
    if (!created_ || graphicsContext_ == nullptr)
        return;

    const unsigned long black =
        BlackPixel(display_, DefaultScreen(display_));

    const unsigned long white =
        WhitePixel(display_, DefaultScreen(display_));

    XSetForeground(display_, graphicsContext_, black);

    XDrawString(
        display_, window_, graphicsContext_,
        20, 465,
        "Character editor - 64x64",
        25
    );

    auto drawButton = [&](int x, int y, int width,
        const char* label, bool active)
        {
            XSetForeground(
                display_,
                graphicsContext_,
                active ? GetColor(display_, 180, 210, 255) : white
            );

            XFillRectangle(
                display_,
                window_,
                graphicsContext_,
                x, y,
                width, 35
            );

            XSetForeground(display_, graphicsContext_, black);

            XDrawRectangle(
                display_,
                window_,
                graphicsContext_,
                x, y,
                width, 35
            );

            XDrawString(
                display_,
                window_,
                graphicsContext_,
                x + 10,
                y + 23,
                label,
                static_cast<int>(std::string(label).size())
            );
        };

    drawButton(20, 480, 95, "Pencil", tool_ == 0);
    drawButton(125, 480, 95, "Eraser", tool_ == 1);
    drawButton(230, 480, 95, "Clear", false);
    drawButton(335, 480, 165, "Done", false);

    XSetForeground(display_, graphicsContext_, black);

    XDrawString(
        display_, window_, graphicsContext_,
        20, 535,
        "Color palette:",
        14
    );

    const std::uint8_t colors[7][3] = {
        {255, 255, 255},
        {255, 0, 0},
        {0, 255, 0},
        {255, 255, 0},
        {0, 0, 255},
        {139, 69, 19},
        {0, 0, 0}
    };

    for (int i = 0; i < 7; ++i)
    {
        const int x = 25 + i * 60;

        XSetForeground(
            display_,
            graphicsContext_,
            GetColor(
                display_,
                colors[i][0],
                colors[i][1],
                colors[i][2]
            )
        );

        XFillRectangle(
            display_,
            window_,
            graphicsContext_,
            x,
            545,
            42,
            40
        );

        XSetForeground(display_, graphicsContext_, black);

        XDrawRectangle(
            display_,
            window_,
            graphicsContext_,
            x,
            545,
            42,
            40
        );
    }
}

void LinuxCharacterEditor::PaintAt(int x, int y)
{
    const int canvasX = x - CANVAS_X;
    const int canvasY = y - CANVAS_Y;

    const int pixelX = canvasX / PIXEL_SIZE;
    const int pixelY = canvasY / PIXEL_SIZE;

    if (pixelX < 0 || pixelY < 0 ||
        pixelX >= CANVAS_WIDTH ||
        pixelY >= CANVAS_HEIGHT)
    {
        return;
    }

    const int radius = std::max(0, brushSize_ / 2);

    for (int dy = -radius; dy <= radius; ++dy)
    {
        for (int dx = -radius; dx <= radius; ++dx)
        {
            const int px = pixelX + dx;
            const int py = pixelY + dy;

            if (px < 0 || py < 0 ||
                px >= CANVAS_WIDTH ||
                py >= CANVAS_HEIGHT)
            {
                continue;
            }

            const std::size_t index =
                (
                    static_cast<std::size_t>(py) *
                    CANVAS_WIDTH +
                    px
                    ) * 4;

            if (tool_ == 1)
            {
                pixels_[index + 0] = 0;
                pixels_[index + 1] = 0;
                pixels_[index + 2] = 0;
                pixels_[index + 3] = 0;
            }
            else
            {
                pixels_[index + 0] = colorB_;
                pixels_[index + 1] = colorG_;
                pixels_[index + 2] = colorR_;
                pixels_[index + 3] = 255;
            }
        }
    }
}

void LinuxCharacterEditor::SetTool(int tool)
{
    tool_ = tool;
}

void LinuxCharacterEditor::SetColor(
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b)
{
    colorR_ = r;
    colorG_ = g;
    colorB_ = b;

    tool_ = 0;
}

void LinuxCharacterEditor::ClearCanvas()
{
    std::fill(pixels_.begin(), pixels_.end(), 0);

    DrawCanvas();
    XFlush(display_);
}

void LinuxCharacterEditor::ApplyAndClose()
{
    if (renderer_ == nullptr)
        return;

    renderer_->SetCharacterPixels(pixels_);
    renderer_->SetCharacterCreated(
        renderer_->HasCharacterPixels()
    );

    renderer_->SaveState();

    drawing_ = false;

    XUnmapWindow(display_, window_);
    XFlush(display_);
}

#endif
