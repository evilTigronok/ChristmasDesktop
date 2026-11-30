#pragma once

#ifdef _WIN32

#include <windows.h>

#include <cstdint>
#include <vector>

class Renderer;

class CharacterEditor
{
public:
    explicit CharacterEditor(Renderer& renderer);
    ~CharacterEditor();

    bool Create();
    void Show();
    void Destroy();

private:
    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    static LRESULT CALLBACK CanvasWindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    void CreateControls();
    void ApplyAndClose();
    void ClearCanvas();
    void DrawCanvas(HDC dc);
    void PaintAt(int x, int y);
    void SetTool(int tool);
    void SetColor(std::uint8_t r, std::uint8_t g, std::uint8_t b);

    Renderer& renderer_;
    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND canvas_ = nullptr;
    HWND doneButton_ = nullptr;
    HWND clearButton_ = nullptr;
    HWND pencilButton_ = nullptr;
    HWND eraserButton_ = nullptr;

    std::vector<std::uint8_t> pixels_;

    int tool_ = 0;
    int brushSize_ = 2;

    std::uint8_t colorR_ = 255;
    std::uint8_t colorG_ = 255;
    std::uint8_t colorB_ = 255;

    bool drawing_ = false;
};

#endif
