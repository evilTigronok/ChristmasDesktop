#include "LinuxControlPanel.h"
#include "Core/Settings.h"

#ifdef __linux__

#include "Renderer/Renderer.h"

#include <algorithm>
#include <string>
#include <vector>
#include <cstdint>

namespace
{
    constexpr int kHeaderHeight = 50;
    constexpr int kViewportTop = 50;
    constexpr int kViewportHeight = 500;
    constexpr int kFooterTop = 560;
    constexpr int kButtonHeight = 32;
    constexpr int kButtonGap = 10;
    constexpr int kContentHeight = 700;
    constexpr int kTrackLeft = 210;
    constexpr int kTrackWidth = 200;
}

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

    wmDeleteWindow_ = XInternAtom(display_, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display_, window_, &wmDeleteWindow_, 1);

    graphicsContext_ = XCreateGC(display_, window_, 0, nullptr);
    if (!graphicsContext_)
    {
        Destroy();
        return false;
    }

    contentHeight_ = kContentHeight;
    contentPixmap_ = XCreatePixmap(
        display_,
        window_,
        static_cast<unsigned int>(width_ - scrollBarWidth_),
        static_cast<unsigned int>(contentHeight_),
        static_cast<unsigned int>(DefaultDepth(display_, screen))
    );

    if (!contentPixmap_)
    {
        Destroy();
        return false;
    }

    contentGraphicsContext_ = XCreateGC(display_, contentPixmap_, 0, nullptr);
    if (!contentGraphicsContext_)
    {
        Destroy();
        return false;
    }

    if (!characterEditor_.Create(display_, renderer))
    {
        Destroy();
        return false;
    }

    scrollOffset_ = 0;
    activeSlider_ = -1;
    draggingScrollBar_ = false;

    XMapRaised(display_, window_);
    XFlush(display_);

    created_ = true;
    Draw();
    return true;
}

void LinuxControlPanel::HandleEvent(const XEvent& event, bool& running)
{
    if (!created_)
        return;

    characterEditor_.HandleEvent(event);

    if (event.xany.window != window_)
        return;

    if (event.type == Expose)
    {
        Draw();
        return;
    }

    if (event.type == ClientMessage)
    {
        if (static_cast<Atom>(event.xclient.data.l[0]) == wmDeleteWindow_)
            running = false;
        return;
    }

    if (event.type == ButtonRelease)
    {
        activeSlider_ = -1;
        draggingScrollBar_ = false;
        return;
    }

    if (event.type == ButtonPress)
    {
        const int x = event.xbutton.x;
        const int y = event.xbutton.y;

        // Mouse wheel: Button4 = up, Button5 = down.
        if (event.xbutton.button == Button4)
        {
            HandleScroll(-60);
            return;
        }
        if (event.xbutton.button == Button5)
        {
            HandleScroll(60);
            return;
        }

        if (event.xbutton.button != Button1)
            return;

        // Scrollbar interaction.
        const int viewportBottom = kViewportTop + kViewportHeight;
        if (x >= width_ - scrollBarWidth_ && y >= kViewportTop && y < viewportBottom)
        {
            const int maxOffset = std::max(0, contentHeight_ - kViewportHeight);
            if (maxOffset > 0)
            {
                const int thumbHeight = std::max(
                    30,
                    kViewportHeight * kViewportHeight / contentHeight_);
                const int thumbTravel = kViewportHeight - thumbHeight;
                const int thumbY = kViewportTop +
                    (scrollOffset_ * thumbTravel / maxOffset);

                if (y >= thumbY && y <= thumbY + thumbHeight)
                {
                    draggingScrollBar_ = true;
                    scrollDragStartY_ = y;
                    scrollDragStartOffset_ = scrollOffset_;
                }
                else
                {
                    const int targetY = y - kViewportTop - thumbHeight / 2;
                    scrollOffset_ = thumbTravel > 0
                        ? targetY * maxOffset / thumbTravel
                        : 0;
                    scrollOffset_ = std::clamp(scrollOffset_, 0, maxOffset);
                    Draw();
                }
            }
            return;
        }

        // Fixed footer actions.
        if (y >= kFooterTop)
        {
            RenderSettings& settings = renderer_->GetSettings();

            const int buttonWidth = (width_ - 50) / 2;
            const int leftX = 20;
            const int rightX = leftX + buttonWidth + 10;

            auto insideButton = [&](int bx, int by, int bw)
            {
                return x >= bx && x <= bx + bw &&
                       y >= by && y <= by + kButtonHeight;
            };

            const int row1 = 568;
            const int row2 = 610;
            const int exitY = 652;

            if (insideButton(leftX, row1, buttonWidth))
            {
                renderer_->BeginGarlandPlacement();
                settings.garlandEnabled = true;
                SaveSettings();
                Draw();
                return;
            }

            if (insideButton(rightX, row1, buttonWidth))
            {
                settings.garlandEnabled = false;
                renderer_->ClearGarland();
                SaveSettings();
                Draw();
                return;
            }

            if (insideButton(leftX, row2, buttonWidth))
            {
                characterEditor_.Show();
                return;
            }

            if (insideButton(rightX, row2, buttonWidth))
            {
                std::vector<std::uint8_t> emptyPixels(64 * 64 * 4, 0);
                settings.characterEnabled = false;
                renderer_->SetCharacterPixels(emptyPixels);
                renderer_->SetCharacterCreated(false);
                SaveSettings();
                Draw();
                return;
            }

            if (insideButton(20, exitY, width_ - 40))
            {
                renderer_->SaveState();
                running = false;
                return;
            }

            return;
        }

        // Content coordinates are translated into the scrollable document.
        if (y < kViewportTop || y >= viewportBottom)
            return;

        const int contentY = y - kViewportTop + scrollOffset_;
        RenderSettings& settings = renderer_->GetSettings();

        auto toggle = [&](int top, int bottom, bool& value)
        {
            if (contentY >= top && contentY <= bottom)
            {
                value = !value;
                SaveSettings();
                Draw();
                return true;
            }
            return false;
        };

        if (toggle(85, 110, settings.snowEnabled)) return;
        if (toggle(115, 140, settings.snowGroundEnabled)) return;
        if (toggle(329, 354, settings.treeEnabled)) return;
        if (toggle(449, 474, settings.treeDecorationsEnabled)) return;
        if (toggle(479, 504, settings.treeGarlandEnabled)) return;
        if (toggle(618, 643, settings.characterEnabled)) return;

        if (contentY >= 150 && contentY <= 180) activeSlider_ = 0;
        else if (contentY >= 218 && contentY <= 248) activeSlider_ = 1;
        else if (contentY >= 263 && contentY <= 293) activeSlider_ = 2;
        else if (contentY >= 364 && contentY <= 394) activeSlider_ = 3;
        else if (contentY >= 409 && contentY <= 439) activeSlider_ = 4;
        else if (contentY >= 552 && contentY <= 582) activeSlider_ = 5;
        else if (contentY >= 653 && contentY <= 683) activeSlider_ = 6;
        else
            return;

        UpdateSlider(x);
        return;
    }

    if (event.type == MotionNotify)
    {
        if (draggingScrollBar_)
        {
            const int maxOffset = std::max(0, contentHeight_ - kViewportHeight);
            const int thumbHeight = std::max(
                30,
                kViewportHeight * kViewportHeight / contentHeight_);
            const int thumbTravel = kViewportHeight - thumbHeight;

            if (thumbTravel > 0)
            {
                const int deltaY = event.xmotion.y - scrollDragStartY_;
                scrollOffset_ = scrollDragStartOffset_ +
                    deltaY * maxOffset / thumbTravel;
                scrollOffset_ = std::clamp(scrollOffset_, 0, maxOffset);
                Draw();
            }
            return;
        }

        if (activeSlider_ >= 0)
        {
            UpdateSlider(event.xmotion.x);
            return;
        }
    }
}

void LinuxControlPanel::DrawToggle(int y, const char* label, bool enabled)
{
    XSetForeground(
        display_,
        contentGraphicsContext_,
        BlackPixel(display_, DefaultScreen(display_))
    );

    XDrawString(
        display_, contentPixmap_, contentGraphicsContext_,
        20, y, label,
        static_cast<int>(std::string(label).size())
    );

    const char* state = enabled ? "[ON]" : "[OFF]";
    XDrawString(
        display_, contentPixmap_, contentGraphicsContext_,
        350, y, state,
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
    XDrawString(
        display_, contentPixmap_, contentGraphicsContext_,
        20, y, label,
        static_cast<int>(std::string(label).size())
    );

    const std::string valueText = std::to_string(value);
    XDrawString(
        display_, contentPixmap_, contentGraphicsContext_,
        kTrackLeft, y, valueText.c_str(),
        static_cast<int>(valueText.size())
    );

    const int sliderY = y + 8;
    XDrawLine(
        display_, contentPixmap_, contentGraphicsContext_,
        kTrackLeft, sliderY,
        kTrackLeft + kTrackWidth, sliderY
    );

    const float range = static_cast<float>(maximum - minimum);
    const float ratio = range > 0.0f
        ? std::clamp(static_cast<float>(value - minimum) / range, 0.0f, 1.0f)
        : 0.0f;

    const int knobX = kTrackLeft + static_cast<int>(ratio * kTrackWidth);
    XFillArc(
        display_, contentPixmap_, contentGraphicsContext_,
        knobX - 6, sliderY - 6, 12, 12,
        0, 360 * 64
    );
}

void LinuxControlPanel::DrawContent()
{
    if (!display_ || !contentPixmap_ || !contentGraphicsContext_ || !renderer_)
        return;

    const unsigned long white = WhitePixel(display_, DefaultScreen(display_));
    const unsigned long black = BlackPixel(display_, DefaultScreen(display_));

    XSetForeground(display_, contentGraphicsContext_, white);
    XFillRectangle(
        display_, contentPixmap_, contentGraphicsContext_,
        0, 0, width_ - scrollBarWidth_, contentHeight_
    );

    XSetForeground(display_, contentGraphicsContext_, black);

    const RenderSettings& settings = renderer_->GetSettings();

    auto drawText = [&](int x, int y, const char* text)
    {
        XDrawString(
            display_, contentPixmap_, contentGraphicsContext_,
            x, y, text, static_cast<int>(std::string(text).size())
        );
    };

    auto drawSection = [&](int y, const char* title)
    {
        drawText(20, y, title);
        XDrawLine(
            display_, contentPixmap_, contentGraphicsContext_,
            20, y + 7, width_ - 40, y + 7
        );
    };

    drawSection(68, "SNOW");
    DrawToggle(100, "Snowfall", settings.snowEnabled);
    DrawToggle(130, "Snow accumulation", settings.snowGroundEnabled);
    DrawSlider(160, "Snow amount", settings.snowAmount, 0, 500);

    drawSection(198, "WIND");
    DrawSlider(228, "Wind direction", settings.windDirectionDegrees, -90, 90);
    DrawSlider(273, "Wind speed", settings.windSpeed, 0, 100);

    drawSection(312, "CHRISTMAS TREE");
    DrawToggle(344, "Tree enabled", settings.treeEnabled);
    DrawSlider(374, "Tree X position", settings.treeXPosition, 0, 100);
    DrawSlider(419, "Tree size", settings.treeSizePercent, 25, 200);
    DrawToggle(464, "Tree decorations", settings.treeDecorationsEnabled);
    DrawToggle(494, "Tree garland", settings.treeGarlandEnabled);

    drawSection(532, "GENERAL");
    DrawSlider(562, "Effect opacity", settings.effectOpacity, 0, 100);

    drawSection(601, "CHARACTER");
    DrawToggle(633, "Character enabled", settings.characterEnabled);
    DrawSlider(663, "Character speed", settings.characterSpeed, 10, 200);
}

void LinuxControlPanel::DrawScrollBar()
{
    if (!display_ || !window_)
        return;

    const int x = width_ - scrollBarWidth_;
    const int top = kViewportTop;
    const int maxOffset = std::max(0, contentHeight_ - kViewportHeight);

    XSetForeground(display_, graphicsContext_,
        WhitePixel(display_, DefaultScreen(display_)));
    XFillRectangle(
        display_, window_, graphicsContext_,
        x, top, scrollBarWidth_, kViewportHeight
    );

    XSetForeground(display_, graphicsContext_,
        BlackPixel(display_, DefaultScreen(display_)));
    XDrawRectangle(
        display_, window_, graphicsContext_,
        x, top, scrollBarWidth_ - 1, kViewportHeight - 1
    );

    if (maxOffset == 0)
        return;

    const int thumbHeight = std::max(
        30,
        kViewportHeight * kViewportHeight / contentHeight_);
    const int thumbTravel = kViewportHeight - thumbHeight;
    const int thumbY = top + scrollOffset_ * thumbTravel / maxOffset;

    XFillRectangle(
        display_, window_, graphicsContext_,
        x + 2, thumbY, scrollBarWidth_ - 4, thumbHeight
    );
}

void LinuxControlPanel::HandleScroll(int delta)
{
    const int maxOffset = std::max(0, contentHeight_ - kViewportHeight);
    scrollOffset_ = std::clamp(scrollOffset_ + delta, 0, maxOffset);
    Draw();
}

void LinuxControlPanel::Draw()
{
    if (!display_ || !window_ || !graphicsContext_ || !renderer_)
        return;

    const unsigned long white = WhitePixel(display_, DefaultScreen(display_));
    const unsigned long black = BlackPixel(display_, DefaultScreen(display_));

    XSetForeground(display_, graphicsContext_, white);
    XFillRectangle(display_, window_, graphicsContext_, 0, 0, width_, height_);

    XSetForeground(display_, graphicsContext_, black);
    const char* title = "ChristmasDesktop - Effects";
    XDrawString(
        display_, window_, graphicsContext_,
        20, 30, title, static_cast<int>(std::string(title).size())
    );
    XDrawLine(display_, window_, graphicsContext_, 20, 42, width_ - 20, 42);

    DrawContent();

    // Copy only the visible slice of the content pixmap into the viewport.
    XCopyArea(
        display_,
        contentPixmap_,
        window_,
        graphicsContext_,
        0,
        scrollOffset_,
        static_cast<unsigned int>(width_ - scrollBarWidth_),
        static_cast<unsigned int>(kViewportHeight),
        0,
        kViewportTop
    );

    DrawScrollBar();

    // Fixed footer with actions.
    XSetForeground(display_, graphicsContext_, white);
    XFillRectangle(
        display_, window_, graphicsContext_,
        0, kFooterTop, width_, height_ - kFooterTop
    );
    XSetForeground(display_, graphicsContext_, black);

    XDrawLine(
        display_, window_, graphicsContext_,
        20, kFooterTop, width_ - 20, kFooterTop
    );

    const int buttonWidth = (width_ - 50) / 2;
    const int leftX = 20;
    const int rightX = leftX + buttonWidth + 10;

    auto drawButton = [&](int x, int y, int w, const char* label)
    {
        XDrawRectangle(
            display_, window_, graphicsContext_,
            x, y, w, kButtonHeight
        );
        XDrawString(
            display_, window_, graphicsContext_,
            x + 10, y + 21, label,
            static_cast<int>(std::string(label).size())
        );
    };

    drawButton(leftX, 568, buttonWidth, "Draw Garland");
    drawButton(rightX, 568, buttonWidth, "Clear Garland");
    drawButton(leftX, 610, buttonWidth, "Edit Character");
    drawButton(rightX, 610, buttonWidth, "Clear Character");
    drawButton(20, 652, width_ - 40, "Save and Exit");

    XFlush(display_);
}

void LinuxControlPanel::UpdateSlider(int x)
{
    if (!renderer_)
        return;

    const float ratio = std::clamp(
        static_cast<float>(x - kTrackLeft) / kTrackWidth,
        0.0f,
        1.0f
    );

    RenderSettings& settings = renderer_->GetSettings();

    switch (activeSlider_)
    {
    case 0:
        settings.snowAmount = static_cast<int>(ratio * 500.0f);
        break;
    case 1:
        settings.windDirectionDegrees =
            static_cast<int>(-90.0f + ratio * 180.0f);
        break;
    case 2:
        settings.windSpeed = static_cast<int>(ratio * 100.0f);
        break;
    case 3:
        settings.treeXPosition = static_cast<int>(ratio * 100.0f);
        break;
    case 4:
        settings.treeSizePercent =
            static_cast<int>(25.0f + ratio * 175.0f);
        break;
    case 5:
        settings.effectOpacity = static_cast<int>(ratio * 100.0f);
        break;
    case 6:
        settings.characterSpeed =
            static_cast<int>(10.0f + ratio * 190.0f);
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
        if (contentGraphicsContext_ != nullptr)
        {
            XFreeGC(display_, contentGraphicsContext_);
            contentGraphicsContext_ = nullptr;
        }

        if (contentPixmap_ != 0)
        {
            XFreePixmap(display_, contentPixmap_);
            contentPixmap_ = 0;
        }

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
    scrollOffset_ = 0;
    contentHeight_ = 0;
    draggingScrollBar_ = false;
    created_ = false;
}

#endif
