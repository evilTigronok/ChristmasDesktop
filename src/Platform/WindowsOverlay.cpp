#include "WindowsOverlay.h"

#ifdef _WIN32

#include <windows.h>

#include <algorithm>
#include <iterator>
#include <iostream>
#include <cstdint>
#include <cstring>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

WindowsOverlay::WindowsOverlay()
{
    instance_ = GetModuleHandleW(nullptr);
}

WindowsOverlay::~WindowsOverlay()
{
    Destroy();
}

bool WindowsOverlay::Create()
{
    const wchar_t* className =
        L"ChristmasDesktopLayeredOverlay";

    WNDCLASSEXW wc{};

    wc.cbSize =
        sizeof(WNDCLASSEXW);

    wc.lpfnWndProc =
        WindowProc;

    wc.hInstance =
        instance_;

    wc.lpszClassName =
        className;

    wc.hCursor =
        nullptr;

    wc.hbrBackground =
        nullptr;

    if (!RegisterClassExW(&wc))
    {
        if (GetLastError() !=
            ERROR_CLASS_ALREADY_EXISTS)
        {
            std::cerr
                << "RegisterClassExW failed: "
                << GetLastError()
                << std::endl;

            return false;
        }
    }

    width_ =
        GetSystemMetrics(SM_CXSCREEN);

    height_ =
        GetSystemMetrics(SM_CYSCREEN);

    /*
        Здесь WS_EX_LAYERED нужен специально.

        В отличие от предыдущего варианта
        мы НЕ создаём WGL/OpenGL-контекст
        непосредственно на этом HWND.

        Содержимое передаётся через
        UpdateLayeredWindow().
    */
    hwnd_ = CreateWindowExW(
        WS_EX_LAYERED |
        WS_EX_TOOLWINDOW |
        WS_EX_NOACTIVATE |
        WS_EX_TRANSPARENT,

        className,
        L"Christmas Desktop",

        WS_POPUP,

        0,
        0,
        width_,
        height_,

        nullptr,
        nullptr,
        instance_,
        this
    );

    if (hwnd_ == nullptr)
    {
        std::cerr
            << "CreateWindowExW failed: "
            << GetLastError()
            << std::endl;

        return false;
    }

    CreatePencilCursor();

    /*
        Создаём совместимый DC.
    */
    HDC screenDC =
        GetDC(nullptr);

    if (screenDC == nullptr)
    {
        std::cerr
            << "GetDC failed."
            << std::endl;

        Destroy();
        return false;
    }

    memoryDC_ =
        CreateCompatibleDC(screenDC);

    ReleaseDC(
        nullptr,
        screenDC
    );

    if (memoryDC_ == nullptr)
    {
        std::cerr
            << "CreateCompatibleDC failed."
            << std::endl;

        Destroy();
        return false;
    }

    /*
        Создаём 32-bit DIB.

        Формат:
            BGRA

        Альфа-канал используется Windows
        для per-pixel transparency.
    */

    BITMAPINFO bitmapInfo{};

    bitmapInfo.bmiHeader.biSize =
        sizeof(BITMAPINFOHEADER);

    bitmapInfo.bmiHeader.biWidth =
        width_;

    /*
        Отрицательная высота означает
        top-down bitmap.
    */
    bitmapInfo.bmiHeader.biHeight =
        -height_;

    bitmapInfo.bmiHeader.biPlanes =
        1;

    bitmapInfo.bmiHeader.biBitCount =
        32;

    bitmapInfo.bmiHeader.biCompression =
        BI_RGB;

    bitmap_ =
        CreateDIBSection(
            memoryDC_,
            &bitmapInfo,
            DIB_RGB_COLORS,
            &bitmapBits_,
            nullptr,
            0
        );

    if (bitmap_ == nullptr)
    {
        std::cerr
            << "CreateDIBSection failed."
            << std::endl;

        Destroy();
        return false;
    }

    oldBitmap_ =
        static_cast<HBITMAP>(
            SelectObject(
                memoryDC_,
                bitmap_
            )
            );

    /*
        Полностью очищаем bitmap.

        BGRA = 0,0,0,0
        означает:
        полностью прозрачный пиксель.
    */
    ZeroMemory(
        bitmapBits_,
        static_cast<size_t>(width_) *
        static_cast<size_t>(height_) *
        4
    );

    /*
        Первоначально передаём
        полностью прозрачный слой Windows.
    */
    if (!UpdateLayeredBitmap())
    {
        Destroy();
        return false;
    }

    /*
        TOPMOST, но без активации.
    */
    SetWindowPos(
        hwnd_,
        HWND_TOPMOST,
        0,
        0,
        width_,
        height_,
        SWP_NOACTIVATE
    );

    return true;
}

bool WindowsOverlay::UpdateLayeredBitmap()
{
    if (hwnd_ == nullptr ||
        memoryDC_ == nullptr)
    {
        return false;
    }

    POINT position{};

    position.x = 0;
    position.y = 0;

    SIZE size{};

    size.cx = width_;
    size.cy = height_;

    POINT sourcePosition{};

    sourcePosition.x = 0;
    sourcePosition.y = 0;

    BLENDFUNCTION blend{};

    blend.BlendOp =
        AC_SRC_OVER;

    blend.BlendFlags =
        0;

    blend.SourceConstantAlpha =
        255;

    blend.AlphaFormat =
        AC_SRC_ALPHA;

    const BOOL result =
        UpdateLayeredWindow(
            hwnd_,
            nullptr,
            &position,
            &size,
            memoryDC_,
            &sourcePosition,
            0,
            &blend,
            ULW_ALPHA
        );

    if (!result)
    {
        std::cerr
            << "UpdateLayeredWindow failed: "
            << GetLastError()
            << std::endl;

        return false;
    }

    return true;
}

void WindowsOverlay::Show()
{
    if (hwnd_ == nullptr)
        return;

    ShowWindow(
        hwnd_,
        SW_SHOWNOACTIVATE
    );

    SetWindowPos(
        hwnd_,
        HWND_TOPMOST,
        0,
        0,
        width_,
        height_,
        SWP_NOACTIVATE |
        SWP_SHOWWINDOW
    );

    UpdateLayeredBitmap();
}

void WindowsOverlay::Hide()
{
    if (hwnd_ == nullptr)
        return;

    ShowWindow(
        hwnd_,
        SW_HIDE
    );
}

void WindowsOverlay::Render(const void* pixels)
{
    if (pixels == nullptr ||
        bitmapBits_ == nullptr)
    {
        return;
    }

    const std::size_t size =
        static_cast<std::size_t>(width_) *
        static_cast<std::size_t>(height_) *
        4;

    std::memcpy(
        bitmapBits_,
        pixels,
        size
    );

    if (interactionCapture_)
    {
        auto* bytes = static_cast<std::uint8_t*>(bitmapBits_);
        const std::size_t pixelCount = size / 4u;
        for (std::size_t i = 0; i < pixelCount; ++i)
        {
            if (bytes[i * 4u + 3u] == 0)
                bytes[i * 4u + 3u] = 1;
        }
    }

    UpdateLayeredBitmap();

    // Поддерживаем overlay выше обычных окон.
    SetWindowPos(
        hwnd_,
        HWND_TOPMOST,
        0,
        0,
        0,
        0,
        SWP_NOMOVE |
        SWP_NOSIZE |
        SWP_NOACTIVATE |
        SWP_NOOWNERZORDER
    );
}

void WindowsOverlay::SetInteractionCapture(bool active)
{
    if (hwnd_ == nullptr || interactionCapture_ == active)
        return;

    interactionCapture_ = active;
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    if (active)
        exStyle &= ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT);
    else
        exStyle |= WS_EX_TRANSPARENT;

    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, exStyle);
    SetWindowPos(
        hwnd_, HWND_TOPMOST, 0, 0, width_, height_,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED
    );

    if (!active)
        SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
}

bool WindowsOverlay::CreatePencilCursor()
{
    constexpr int N = 32;
    BYTE andMask[N * N / 8];
    BYTE xorMask[N * N / 8];
    std::fill(std::begin(andMask), std::end(andMask), 0xFF);
    std::fill(std::begin(xorMask), std::end(xorMask), 0x00);

    auto pixel = [&](int x, int y, bool white)
    {
        if (x < 0 || y < 0 || x >= N || y >= N) return;
        const int index = y * 4 + x / 8;
        const BYTE bit = static_cast<BYTE>(0x80u >> (x % 8));
        andMask[index] &= static_cast<BYTE>(~bit);
        if (white) xorMask[index] |= bit;
    };

    for (int step = 0; step < 25; ++step)
    {
        const int x = 4 + step;
        const int y = 27 - step;
        for (int w = -2; w <= 2; ++w)
        {
            pixel(x + w, y, w == -2 || w == 2);
            pixel(x, y + w, w == -2 || w == 2);
        }
    }
    for (int i = 0; i < 4; ++i)
    {
        pixel(2 + i, 29 - i, false);
        pixel(27 + i, 4 - i, true);
    }

    pencilCursor_ = CreateCursor(instance_, 3, 28, N, N, andMask, xorMask);
    return pencilCursor_ != nullptr;
}

void WindowsOverlay::Destroy()
{
    interactionCapture_ = false;
    if (pencilCursor_ != nullptr)
    {
        DestroyCursor(pencilCursor_);
        pencilCursor_ = nullptr;
    }

    if (bitmap_ != nullptr)
    {
        if (memoryDC_ != nullptr)
        {
            SelectObject(
                memoryDC_,
                oldBitmap_
            );
        }

        DeleteObject(
            bitmap_
        );

        bitmap_ = nullptr;
        oldBitmap_ = nullptr;
        bitmapBits_ = nullptr;
    }

    if (memoryDC_ != nullptr)
    {
        DeleteDC(
            memoryDC_
        );

        memoryDC_ = nullptr;
    }

    if (hwnd_ != nullptr)
    {
        DestroyWindow(
            hwnd_
        );

        hwnd_ = nullptr;
    }
}

HWND WindowsOverlay::GetHandle() const
{
    return hwnd_;
}

LRESULT CALLBACK
WindowsOverlay::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto* self = reinterpret_cast<WindowsOverlay*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<WindowsOverlay*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }

    switch (message)
    {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_NCHITTEST:
        return self != nullptr && self->interactionCapture_ ? HTCLIENT : HTTRANSPARENT;
    case WM_SETCURSOR:
        if (self != nullptr && self->interactionCapture_ && LOWORD(lParam) == HTCLIENT)
        {
            SetCursor(self->pencilCursor_ != nullptr
                ? self->pencilCursor_
                : LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
            return TRUE;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

int WindowsOverlay::GetWidth() const
{
    return width_;
}

int WindowsOverlay::GetHeight() const
{
    return height_;
}


#endif