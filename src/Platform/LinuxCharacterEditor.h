
#pragma once

#ifdef __linux__

#include <X11/Xlib.h>

#include <cstdint>
#include <vector>

class Renderer;

class LinuxCharacterEditor
{
public:
    LinuxCharacterEditor() = default;
    ~LinuxCharacterEditor();

    bool Create(Display* display, Renderer& renderer);
    void Show();
    void Destroy();

    void HandleEvent(const XEvent& event);

    Window GetWindow() const;

private:
    void Draw();
    void DrawCanvas();
    void DrawControls();

    void PaintAt(int x, int y);
    void SetTool(int tool);
    void SetColor(
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b
    );

    void ClearCanvas();
    void ApplyAndClose();

    Display* display_ = nullptr;
    Window window_ = 0;
    GC graphicsContext_ = nullptr;
    Atom wmDeleteWindow_ = None;

    Renderer* renderer_ = nullptr;

    std::vector<std::uint8_t> pixels_;

    int tool_ = 0;
    int brushSize_ = 2;

    std::uint8_t colorR_ = 255;
    std::uint8_t colorG_ = 255;
    std::uint8_t colorB_ = 255;

    bool drawing_ = false;
    bool created_ = false;
};

#endif
