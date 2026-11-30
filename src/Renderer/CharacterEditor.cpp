#include "CharacterEditor.h"

#ifdef _WIN32

#include "../Renderer/Renderer.h"
#include "../Renderer/CharacterSystem.h"

#include <algorithm>
#include <cstdint>
#include <windowsx.h>

namespace
{
    constexpr int WINDOW_WIDTH = 520;
    constexpr int WINDOW_HEIGHT = 620;
    constexpr int CANVAS_SIZE = 448;
    constexpr int PIXEL_SCALE = 7;
    constexpr int CANVAS_X = 20;
    constexpr int CANVAS_Y = 20;

    constexpr int ID_CANVAS = 1001;
    constexpr int ID_PENCIL = 1002;
    constexpr int ID_ERASER = 1003;
    constexpr int ID_CLEAR = 1004;
    constexpr int ID_DONE = 1005;

    constexpr wchar_t CANVAS_CLASS[] =
        L"ChristmasDesktopCharacterCanvas";
}

CharacterEditor::CharacterEditor(Renderer& renderer)
    : renderer_(renderer),
      pixels_(
          static_cast<std::size_t>(CharacterSystem::WIDTH) *
          static_cast<std::size_t>(CharacterSystem::HEIGHT) * 4u,
          0
      )
{
    instance_ = GetModuleHandleW(nullptr);
}

CharacterEditor::~CharacterEditor()
{
    Destroy();
}

bool CharacterEditor::Create()
{
    if (window_ != nullptr)
        return true;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance_;
    wc.lpszClassName = L"ChristmasDesktopCharacterEditor";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassExW(&wc) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        return false;
    }

    WNDCLASSEXW canvasClass{};
    canvasClass.cbSize = sizeof(canvasClass);
    canvasClass.lpfnWndProc = CanvasWindowProc;
    canvasClass.hInstance = instance_;
    canvasClass.lpszClassName = CANVAS_CLASS;
    canvasClass.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    canvasClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassExW(&canvasClass) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        return false;
    }

    window_ = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        wc.lpszClassName,
        L"ChristmasDesktop \u2014 \u0420\u0438\u0441\u043e\u0432\u0430\u043d\u0438\u0435 \u043f\u0435\u0440\u0441\u043e\u043d\u0430\u0436\u0430",
        WS_OVERLAPPED |
        WS_CAPTION |
        WS_SYSMENU,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        nullptr,
        nullptr,
        instance_,
        this
    );

    if (window_ == nullptr)
        return false;

    const auto& current =
        renderer_.GetCharacterPixels();

    if (current.size() == pixels_.size())
        pixels_ = current;

    CreateControls();
    return true;
}

void CharacterEditor::Show()
{
    if (!Create())
        return;

    ShowWindow(window_, SW_SHOWNORMAL);
    SetForegroundWindow(window_);
    InvalidateRect(canvas_, nullptr, FALSE);
}

void CharacterEditor::Destroy()
{
    if (window_ != nullptr)
    {
        DestroyWindow(window_);
        window_ = nullptr;
        canvas_ = nullptr;
    }
}

void CharacterEditor::CreateControls()
{
    canvas_ = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        CANVAS_CLASS,
        L"",
        WS_CHILD | WS_VISIBLE,
        CANVAS_X,
        CANVAS_Y,
        CANVAS_SIZE,
        CANVAS_SIZE,
        window_,
        reinterpret_cast<HMENU>(ID_CANVAS),
        instance_,
        this
    );

    pencilButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\u041a\u0430\u0440\u0430\u043d\u0434\u0430\u0448",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        20,
        485,
        100,
        32,
        window_,
        reinterpret_cast<HMENU>(ID_PENCIL),
        instance_,
        nullptr
    );

    eraserButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\u041b\u0430\u0441\u0442\u0438\u043a",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        130,
        485,
        100,
        32,
        window_,
        reinterpret_cast<HMENU>(ID_ERASER),
        instance_,
        nullptr
    );

    clearButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\u041e\u0447\u0438\u0441\u0442\u0438\u0442\u044c",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        240,
        485,
        100,
        32,
        window_,
        reinterpret_cast<HMENU>(ID_CLEAR),
        instance_,
        nullptr
    );

    doneButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\u0413\u043e\u0442\u043e\u0432\u043e",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        350,
        485,
        100,
        32,
        window_,
        reinterpret_cast<HMENU>(ID_DONE),
        instance_,
        nullptr
    );

    const struct Color
    {
        const wchar_t* name;
    } colors[] =
    {
        { L"\u0411\u0435\u043b\u044b\u0439" },
        { L"\u041a\u0440\u0430\u0441\u043d\u044b\u0439" },
        { L"\u0417\u0435\u043b\u0451\u043d\u044b\u0439" },
        { L"\u0416\u0451\u043b\u0442\u044b\u0439" },
        { L"\u0421\u0438\u043d\u0438\u0439" },
        { L"\u041a\u043e\u0440\u0438\u0447\u043d\u0435\u0432\u044b\u0439" },
        { L"\u0427\u0451\u0440\u043d\u044b\u0439" }
    };

    int x = 20;

    for (int i = 0; i < 7; ++i)
    {
        CreateWindowExW(
            0,
            L"BUTTON",
            colors[i].name,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            x,
            525,
            62,
            30,
            window_,
            reinterpret_cast<HMENU>(
                static_cast<INT_PTR>(2000 + i)
            ),
            instance_,
            nullptr
        );

        x += 68;
    }
}

void CharacterEditor::ApplyAndClose()
{
    renderer_.SetCharacterPixels(pixels_);
    renderer_.SetCharacterCreated(renderer_.HasCharacterPixels());
    renderer_.SaveState();

    ShowWindow(window_, SW_HIDE);
}

void CharacterEditor::ClearCanvas()
{
    std::fill(pixels_.begin(), pixels_.end(), 0);
    InvalidateRect(canvas_, nullptr, FALSE);
}

void CharacterEditor::SetTool(int tool)
{
    tool_ = tool;
}

void CharacterEditor::SetColor(
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b)
{
    colorR_ = r;
    colorG_ = g;
    colorB_ = b;
    tool_ = 0;
}

void CharacterEditor::PaintAt(int x, int y)
{
    if (x < 0 || y < 0 ||
        x >= CANVAS_SIZE ||
        y >= CANVAS_SIZE)
    {
        return;
    }

    const int pixelX = x / PIXEL_SCALE;
    const int pixelY = y / PIXEL_SCALE;
    const int radius = std::max(0, brushSize_ / 2);

    for (int dy = -radius; dy <= radius; ++dy)
    {
        for (int dx = -radius; dx <= radius; ++dx)
        {
            const int px = pixelX + dx;
            const int py = pixelY + dy;

            if (px < 0 || py < 0 ||
                px >= CharacterSystem::WIDTH ||
                py >= CharacterSystem::HEIGHT)
            {
                continue;
            }

            const std::size_t index =
                (
                    static_cast<std::size_t>(py) *
                    CharacterSystem::WIDTH +
                    static_cast<std::size_t>(px)
                ) * 4u;

            if (tool_ == 1)
            {
                pixels_[index + 0] = 0;
                pixels_[index + 1] = 0;
                pixels_[index + 2] = 0;
                pixels_[index + 3] = 0;
            }
            else
            {
                // BGRA — именно такой формат использует основной буфер.
                pixels_[index + 0] = colorB_;
                pixels_[index + 1] = colorG_;
                pixels_[index + 2] = colorR_;
                pixels_[index + 3] = 255;
            }
        }
    }

    InvalidateRect(canvas_, nullptr, FALSE);
}

void CharacterEditor::DrawCanvas(HDC dc)
{
    RECT rect{};
    GetClientRect(canvas_, &rect);

    HBRUSH background = CreateSolidBrush(RGB(35, 35, 35));
    FillRect(dc, &rect, background);
    DeleteObject(background);

    HBRUSH gridBrush = GetStockBrush(BLACK_BRUSH);

    for (int y = 0; y < CharacterSystem::HEIGHT; ++y)
    {
        for (int x = 0; x < CharacterSystem::WIDTH; ++x)
        {
            const std::size_t index =
                (
                    static_cast<std::size_t>(y) *
                    CharacterSystem::WIDTH +
                    static_cast<std::size_t>(x)
                ) * 4u;

            const std::uint8_t a = pixels_[index + 3];

            COLORREF color = RGB(50, 50, 50);

            if (a != 0)
            {
                color = RGB(
                    pixels_[index + 2],
                    pixels_[index + 1],
                    pixels_[index + 0]
                );
            }

            RECT cell{
                x * PIXEL_SCALE,
                y * PIXEL_SCALE,
                (x + 1) * PIXEL_SCALE,
                (y + 1) * PIXEL_SCALE
            };

            HBRUSH brush = CreateSolidBrush(color);
            FillRect(dc, &cell, brush);
            DeleteObject(brush);
            FrameRect(dc, &cell, gridBrush);
        }
    }
}

LRESULT CALLBACK CharacterEditor::CanvasWindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    auto* self = reinterpret_cast<CharacterEditor*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        auto* createStruct =
            reinterpret_cast<CREATESTRUCTW*>(lParam);

        self = static_cast<CharacterEditor*>(
            createStruct->lpCreateParams
        );

        SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(self)
        );
    }

    if (self == nullptr)
        return DefWindowProcW(hwnd, message, wParam, lParam);

    switch (message)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        self->DrawCanvas(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN:
        self->drawing_ = true;
        SetCapture(hwnd);
        self->PaintAt(
            GET_X_LPARAM(lParam),
            GET_Y_LPARAM(lParam)
        );
        return 0;

    case WM_MOUSEMOVE:
        if (self->drawing_ &&
            (wParam & MK_LBUTTON) != 0)
        {
            self->PaintAt(
                GET_X_LPARAM(lParam),
                GET_Y_LPARAM(lParam)
            );
        }
        return 0;

    case WM_LBUTTONUP:
        self->drawing_ = false;
        ReleaseCapture();
        return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT CALLBACK CharacterEditor::WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    auto* self = reinterpret_cast<CharacterEditor*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        auto* createStruct =
            reinterpret_cast<CREATESTRUCTW*>(lParam);

        self = static_cast<CharacterEditor*>(
            createStruct->lpCreateParams
        );

        SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(self)
        );
    }

    if (self == nullptr)
        return DefWindowProcW(hwnd, message, wParam, lParam);

    switch (message)
    {
    case WM_COMMAND:
    {
        const int id = LOWORD(wParam);

        if (id == ID_PENCIL)
        {
            self->SetTool(0);
            return 0;
        }

        if (id == ID_ERASER)
        {
            self->SetTool(1);
            return 0;
        }

        if (id == ID_CLEAR)
        {
            self->ClearCanvas();
            return 0;
        }

        if (id == ID_DONE)
        {
            self->ApplyAndClose();
            return 0;
        }

        if (id >= 2000 && id < 2007)
        {
            static constexpr std::uint8_t colors[7][3] =
            {
                {255,255,255},
                {230,60,60},
                {70,210,100},
                {255,220,60},
                {80,150,255},
                {145,90,45},
                {20,20,20}
            };

            const int index = id - 2000;

            self->SetColor(
                colors[index][0],
                colors[index][1],
                colors[index][2]
            );

            return 0;
        }

        break;
    }

    case WM_CLOSE:
        self->ApplyAndClose();
        return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

#endif
