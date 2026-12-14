
#include "LinuxControlPanel.h"

#ifdef __linux__

#include "Renderer/Renderer.h"

#include <algorithm>
#include <string>
#include <vector>
#include <cstdint>

LinuxControlPanel::~LinuxControlPanel()
{
    Destroy();
}

bool LinuxControlPanel::Create(Display* display, Renderer& renderer)
{
    if (display == nullptr)
        return false;

    Destroy();

    display_ = display;
    renderer_ = &renderer;

    const int screen = DefaultScreen(display_);
    const Window root = RootWindow(display_, screen);

    window_ = XCreateSimpleWindow(
        display_, root,
        40, 80,
        static_cast<unsigned int>(width_),
        static_cast<unsigned int>(height_),
        1,
        BlackPixel(display_, screen),
        WhitePixel(display_, screen)
    );

    if (window_ == 0)
    {
        display_ = nullptr;
        renderer_ = nullptr;
        return false;
    }

    XStoreName(display_, window_, "ChristmasDesktop - Effects");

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

    XSetWMProtocols(display_, window_, &wmDeleteWindow_, 1);

    graphicsContext_ = XCreateGC(display_, window_, 0, nullptr);

    if (graphicsContext_ == nullptr)
    {
        Destroy();
        return false;
    }
    if (!characterEditor_.Create(display_, renderer))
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

    if (!created_)
        return;

    characterEditor_.HandleEvent(event);

    if (event.xany.window != window_)
        return;

    if (event.type == Expose)
    {
        if (event.xexpose.count == 0)
            Draw();

        return;
    }

    if (event.type == ClientMessage &&
        static_cast<Atom>(event.xclient.data.l[0]) == wmDeleteWindow_)
    {
        running = false;
        return;
    }

    if (event.type == ButtonRelease)
    {
        activeSlider_ = -1;
        return;
    }

    if (event.type == MotionNotify && activeSlider_ >= 0)
    {
        UpdateSlider(event.xmotion.x);
        return;
    }

    if (event.type != ButtonPress || renderer_ == nullptr)
        return;

    const int x = event.xbutton.x;
    const int y = event.xbutton.y;

    auto& settings = renderer_->GetSettings();

    if (y >= 55 && y <= 90)
        settings.snowEnabled = !settings.snowEnabled;

    else if (y >= 95 && y <= 130)
        settings.snowGroundEnabled = !settings.snowGroundEnabled;

    else if (y >= 135 && y <= 170)
        settings.garlandEnabled = !settings.garlandEnabled;

    else if (y >= 175 && y <= 210)
        settings.characterEnabled = !settings.characterEnabled;

    else if (y >= 225 && y <= 270)
    {
        activeSlider_ = 0;
        UpdateSlider(x);
        return;
    }

    else if (y >= 275 && y <= 320)
    {
        activeSlider_ = 1;
        UpdateSlider(x);
        return;
    }

    else if (y >= 325 && y <= 370)
    {
        activeSlider_ = 2;
        UpdateSlider(x);
        return;
    }

    // Начать рисование гирлянды.
    else if (y >= 385 && y <= 420)
    {
        renderer_->BeginGarlandPlacement();

        settings.garlandEnabled = true;

        SaveSettings();
        Draw();
        return;
    }

    // Удалить гирлянду.
    else if (y >= 425 && y <= 460)
    {
        settings.garlandEnabled = false;

        renderer_->ClearGarland();

        Draw();
        return;
    }

    // Открыть редактор персонажа.
    else if (y >= 465 && y <= 500)
    {
        characterEditor_.Show();
        return;
    }

    // Удалить персонажа.
    else if (y >= 505 && y <= 540)
    {
        std::vector<std::uint8_t> emptyPixels(
            64 * 64 * 4,
            0
        );

        settings.characterEnabled = false;

        renderer_->SetCharacterPixels(emptyPixels);
        renderer_->SetCharacterCreated(false);

        SaveSettings();
        Draw();
        return;
    }

    // Выход.
    else if (y >= 545 && y <= 580)
    {
        renderer_->SaveState();
        running = false;
        return;
    }
    else
    {
        return;
    }

    SaveSettings();
    Draw();
}

void LinuxControlPanel::DrawToggle(
    int y,
    const char* label,
    bool enabled)
{
    XSetForeground(display_, graphicsContext_, BlackPixel(
        display_, DefaultScreen(display_)));

    XDrawString(
        display_, window_, graphicsContext_,
        20, y, label,
        static_cast<int>(std::string(label).size())
    );

    const char* state = enabled ? "[ON]" : "[OFF]";

    XDrawString(
        display_, window_, graphicsContext_,
        300, y, state,
        static_cast<int>(std::string(state).size())
    );
}

void LinuxControlPanel::DrawSlider(
    int y,
    const char* label,
    int value,
    int minimum,
    int maximum)
{
    XSetForeground(display_, graphicsContext_, BlackPixel(
        display_, DefaultScreen(display_)));

    const std::string text =
        std::string(label) + ": " + std::to_string(value);

    XDrawString(
        display_, window_, graphicsContext_,
        20, y, text.c_str(),
        static_cast<int>(text.size())
    );

    const int trackLeft = 160;
    const int trackWidth = 180;
    const int trackY = y + 15;

    XDrawLine(
        display_, window_, graphicsContext_,
        trackLeft, trackY,
        trackLeft + trackWidth, trackY
    );

    const float ratio =
        maximum > minimum
        ? static_cast<float>(value - minimum) /
        static_cast<float>(maximum - minimum)
        : 0.0f;

    const int position =
        trackLeft + static_cast<int>(ratio * trackWidth);

    XFillArc(
        display_, window_, graphicsContext_,
        position - 5, trackY - 5,
        10, 10, 0, 360 * 64
    );
}

void LinuxControlPanel::Draw()
{
    if (!created_ || renderer_ == nullptr)
        return;

    const int screen = DefaultScreen(display_);

    XSetForeground(
        display_, graphicsContext_,
        WhitePixel(display_, screen)
    );

    XFillRectangle(
        display_, window_, graphicsContext_,
        0, 0,
        static_cast<unsigned int>(width_),
        static_cast<unsigned int>(height_)
    );

    XSetForeground(
        display_, graphicsContext_,
        BlackPixel(display_, screen)
    );

    const auto& settings = renderer_->GetSettings();

    XDrawString(
        display_, window_, graphicsContext_,
        20, 30, "ChristmasDesktop",
        16
    );

    XDrawLine(
        display_, window_, graphicsContext_,
        20, 40, 360, 40
    );

    DrawToggle(75, "Snowfall", settings.snowEnabled);
    DrawToggle(115, "Snow accumulation", settings.snowGroundEnabled);
    DrawToggle(155, "Garland", settings.garlandEnabled);
    DrawToggle(195, "Character", settings.characterEnabled);

    DrawSlider(
        235, "Snow amount",
        settings.snowAmount, 0, 500
    );

    DrawSlider(
        285, "Opacity",
        settings.effectOpacity, 0, 100
    );

    DrawSlider(
        335, "Character speed",
        settings.characterSpeed, 10, 200
    );

    // Рисование гирлянды.
    XDrawRectangle(
        display_, window_, graphicsContext_,
        20, 385, 340, 35
    );

    XDrawString(
        display_, window_, graphicsContext_,
        75, 408, "DRAW GARLAND - TRACE PATH",
        25
    );

    // Удаление гирлянды.
    XDrawRectangle(
        display_, window_, graphicsContext_,
        20, 425, 340, 35
    );

    XDrawString(
        display_, window_, graphicsContext_,
        125, 448, "CLEAR GARLAND",
        13
    );

    // Редактор персонажа.
    XDrawRectangle(
        display_, window_, graphicsContext_,
        20, 465, 340, 35
    );

    XDrawString(
        display_, window_, graphicsContext_,
        125, 488, "EDIT CHARACTER",
        14
    );

    // Удаление персонажа.
    XDrawRectangle(
        display_, window_, graphicsContext_,
        20, 505, 340, 35
    );

    XDrawString(
        display_, window_, graphicsContext_,
        125, 528, "CLEAR CHARACTER",
        15
    );

    // Выход.
    XDrawRectangle(
        display_, window_, graphicsContext_,
        20, 545, 340, 35
    );

    XDrawString(
        display_, window_, graphicsContext_,
        160, 568, "EXIT",
        4
    );

    XFlush(display_);
}

void LinuxControlPanel::UpdateSlider(int x)
{
    if (renderer_ == nullptr)
        return;

    constexpr int trackLeft = 160;
    constexpr int trackWidth = 180;

    const float ratio = std::clamp(
        static_cast<float>(x - trackLeft) / trackWidth,
        0.0f,
        1.0f
    );

    auto& settings = renderer_->GetSettings();

    switch (activeSlider_)
    {
    case 0:
        settings.snowAmount =
            static_cast<int>(ratio * 500.0f);
        break;

    case 1:
        settings.effectOpacity =
            static_cast<int>(ratio * 100.0f);
        break;

    case 2:
        settings.characterSpeed =
            10 + static_cast<int>(ratio * 190.0f);
        break;

    default:
        return;
    }

    SaveSettings();
    Draw();
}

void LinuxControlPanel::SaveSettings()
{
    if (renderer_ != nullptr)
        renderer_->SaveState();
}

Window LinuxControlPanel::GetWindow() const
{
    return window_;
}

void LinuxControlPanel::Destroy()
{
    characterEditor_.Destroy();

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
    wmDeleteWindow_ = None;
    activeSlider_ = -1;
    created_ = false;
}

#endif
