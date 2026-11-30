#pragma once

#ifdef _WIN32

#include <windows.h>

class WindowsOverlay
{
public:
    WindowsOverlay();
    ~WindowsOverlay();

    bool Create();

    void Show();
    void Hide();
    void Destroy();

    void Render(const void* pixels);

    HWND GetHandle() const;

private:
    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    bool UpdateLayeredBitmap();

private:
    HWND hwnd_ = nullptr;
    HINSTANCE instance_ = nullptr;

    HDC memoryDC_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HBITMAP oldBitmap_ = nullptr;

    void* bitmapBits_ = nullptr;

    int width_ = 0;
    int height_ = 0;
};

#endif