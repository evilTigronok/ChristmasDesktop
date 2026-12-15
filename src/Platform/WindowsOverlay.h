
#pragma once

#ifdef _WIN32

#include "IOverlay.h"

#include <windows.h>

class WindowsOverlay : public IOverlay
{
public:
    WindowsOverlay();
    ~WindowsOverlay() override;

    bool Create() override;

    void Show() override;
    void Hide() override;
    void Destroy() override;

    void Render(const void* pixels) override;
    void SetInteractionCapture(bool active) override;

    HWND GetHandle() const;

    int GetWidth() const override;
    int GetHeight() const override;

private:
    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    bool UpdateLayeredBitmap();
    bool CreatePencilCursor();

private:
    HWND hwnd_ = nullptr;
    HINSTANCE instance_ = nullptr;

    HDC memoryDC_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HBITMAP oldBitmap_ = nullptr;

    void* bitmapBits_ = nullptr;
    HCURSOR pencilCursor_ = nullptr;
    bool interactionCapture_ = false;

    int width_ = 0;
    int height_ = 0;
};

#endif
