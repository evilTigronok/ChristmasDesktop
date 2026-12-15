
#pragma once

#ifdef __linux__

#include "LinuxCharacterEditor.h"

#include <X11/Xlib.h>
#include <X11/Xatom.h>

class Renderer;

class LinuxControlPanel
{
public:
    LinuxControlPanel() = default;
    ~LinuxControlPanel();

    bool Create(Display* display, Renderer& renderer);
    void Destroy();

    void HandleEvent(const XEvent& event, bool& running);

    Window GetWindow() const;

private:
    void Draw();
    void DrawToggle(int y, const char* label, bool enabled);
    void DrawSlider(int y, const char* label, int value,
        int minimum, int maximum);

    void UpdateSlider(int x);
    void SaveSettings();

    Display* display_ = nullptr;
    Window window_ = 0;
    GC graphicsContext_ = nullptr;

    Pixmap contentPixmap_ = 0;
    GC contentGraphicsContext_ = nullptr;

    Renderer* renderer_ = nullptr;
    LinuxCharacterEditor characterEditor_;

    Atom wmDeleteWindow_ = None;

    int width_ = 460;
    int height_ = 700;

    int activeSlider_ = -1;

    bool created_ = false;

    int scrollOffset_ = 0;
    int contentHeight_ = 0;

    int scrollBarWidth_ = 12;
    bool draggingScrollBar_ = false;
    int scrollDragStartY_ = 0;
    int scrollDragStartOffset_ = 0;

    void DrawContent();
    void DrawScrollBar();
    void HandleScroll(int delta);
};

#endif
