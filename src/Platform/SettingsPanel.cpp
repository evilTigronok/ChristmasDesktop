#include "SettingsPanel.h"

#ifdef _WIN32

#include "../Renderer/Renderer.h"

#include <algorithm>
#include <commctrl.h>
#include <iterator>
#include <shellapi.h>
#include <dwmapi.h>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "dwmapi.lib")

namespace
{
    constexpr int BUTTON_WIDTH = 48;
    constexpr int BUTTON_HEIGHT = 48;
    constexpr int BUTTON_HOST_WIDTH = 156;

    constexpr int PANEL_WIDTH = 520;
    constexpr int PANEL_HEIGHT = 980;

    constexpr int ID_SETTINGS_BUTTON = 1001;
    constexpr int ID_RESET_BUTTON = 1002;
    constexpr int ID_EXIT_BUTTON = 1003;

    constexpr int ID_SNOW_SLIDER = 2001;
    constexpr int ID_OPACITY_SLIDER = 2002;
    constexpr int ID_CHARACTER_SPEED_SLIDER = 2003;
    constexpr int ID_WIND_DIRECTION_SLIDER = 2004;
    constexpr int ID_WIND_SPEED_SLIDER = 2005;
    constexpr int ID_TREE_X_SLIDER = 2006;
    constexpr int ID_TREE_SIZE_SLIDER = 2007;

    constexpr int ID_SNOW_CHECKBOX = 3001;
    constexpr int ID_GARLAND_CHECKBOX = 3002;
    constexpr int ID_SNOW_GROUND_CHECKBOX = 3003;
    constexpr int ID_CHARACTER_CHECKBOX = 3004;
    constexpr int ID_TREE_CHECKBOX = 3005;
    constexpr int ID_TREE_DECORATIONS_CHECKBOX = 3006;
    constexpr int ID_TREE_GARLAND_CHECKBOX = 3007;

    constexpr int ID_GARLAND_MODE = 4001;
    constexpr int ID_GARLAND_PALETTE = 4002;

    constexpr int ID_PLACE_GARLAND = 5001;
    constexpr int ID_CLEAR_GARLAND = 5002;

    constexpr int ID_EDIT_CHARACTER = 6001;
    constexpr int ID_DELETE_CHARACTER = 6002;

    constexpr int RESET_BUTTON_X = 52;
    constexpr int EXIT_BUTTON_X = 104;
    constexpr int IDC_ARROW_ID = 32512;

    constexpr COLORREF PANEL_BG = RGB(25, 30, 38);
    constexpr COLORREF PANEL_TEXT = RGB(232, 237, 244);
    constexpr COLORREF BUTTON_BG = RGB(48, 57, 69);
    constexpr COLORREF BUTTON_PRESSED = RGB(35, 43, 53);
    constexpr COLORREF BUTTON_EXIT = RGB(132, 48, 54);

    SettingsPanel* g_outsideClickOwner = nullptr;

    void DrawStyledButton(const DRAWITEMSTRUCT* item)
    {
        if (item == nullptr || item->hwndItem == nullptr)
            return;

        const int id = static_cast<int>(item->CtlID);
        const bool exitButton = id == ID_EXIT_BUTTON;
        const bool selected = (item->itemState & ODS_SELECTED) != 0;
        const bool hovered = (item->itemState & ODS_HOTLIGHT) != 0;
        const bool disabled = (item->itemState & ODS_DISABLED) != 0;
        const COLORREF fill = exitButton
            ? (selected ? RGB(100, 38, 43) : BUTTON_EXIT)
            : (selected ? BUTTON_PRESSED : hovered ? RGB(64, 77, 94) : BUTTON_BG);

        RECT rect = item->rcItem;
        InflateRect(&rect, -2, -2);

        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, 1, exitButton
            ? RGB(174, 76, 80) : RGB(76, 91, 108));
        HGDIOBJ oldBrush = SelectObject(item->hDC, brush);
        HGDIOBJ oldPen = SelectObject(item->hDC, pen);

        RoundRect(item->hDC, rect.left, rect.top, rect.right, rect.bottom, 9, 9);

        SelectObject(item->hDC, oldBrush);
        SelectObject(item->hDC, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        wchar_t text[128]{};
        GetWindowTextW(item->hwndItem, text, static_cast<int>(std::size(text)));

        SetBkMode(item->hDC, TRANSPARENT);
        SetTextColor(item->hDC, disabled
            ? RGB(125, 132, 142) : PANEL_TEXT);

        HFONT font = reinterpret_cast<HFONT>(
            SendMessageW(item->hwndItem, WM_GETFONT, 0, 0)
        );
        bool ownsFont = false;
        if (font == nullptr)
            font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

        const bool toolbarIcon =
            id == ID_SETTINGS_BUTTON || id == ID_RESET_BUTTON ||
            (id == ID_EXIT_BUTTON &&
             (GetWindowLongPtrW(GetParent(item->hwndItem), GWL_STYLE) & WS_POPUP) != 0);

        if (toolbarIcon)
        {
            font = CreateFontW(
                -23, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                L"Segoe UI Symbol"
            );
            ownsFont = font != nullptr;
        }

        HGDIOBJ oldFont = SelectObject(item->hDC, font);
        DrawTextW(
            item->hDC, text, -1, &rect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
        );
        SelectObject(item->hDC, oldFont);
        if (ownsFont)
            DeleteObject(font);

        if ((item->itemState & ODS_FOCUS) != 0)
        {
            InflateRect(&rect, -5, -5);
            DrawFocusRect(item->hDC, &rect);
        }
    }
}

SettingsPanel::SettingsPanel(Renderer& renderer)
    : renderer_(renderer),
      characterEditor_(renderer)
{
    instance_ = GetModuleHandleW(nullptr);
}

SettingsPanel::~SettingsPanel()
{
    Destroy();
}

bool SettingsPanel::Create()
{
    panelBrush_ = CreateSolidBrush(PANEL_BG);
    if (panelBrush_ == nullptr)
        return false;

    panelFont_ = CreateFontW(
        -15, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI"
    );

    INITCOMMONCONTROLSEX controls{};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&controls);

    const wchar_t* hostClass =
        L"ChristmasDesktopSettingsHost";

    const wchar_t* panelClass =
        L"ChristmasDesktopSettingsPanel";

    WNDCLASSEXW hostWindowClass{};
    hostWindowClass.cbSize = sizeof(hostWindowClass);
    hostWindowClass.lpfnWndProc = HostWindowProc;
    hostWindowClass.hInstance = instance_;
    hostWindowClass.lpszClassName = hostClass;
    hostWindowClass.hCursor =
        LoadCursorW(nullptr, MAKEINTRESOURCEW(IDC_ARROW_ID));
    hostWindowClass.hbrBackground = panelBrush_;

    if (!RegisterClassExW(&hostWindowClass) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        return false;
    }

    WNDCLASSEXW panelWindowClass{};
    panelWindowClass.cbSize = sizeof(panelWindowClass);
    panelWindowClass.lpfnWndProc = PanelWindowProc;
    panelWindowClass.hInstance = instance_;
    panelWindowClass.lpszClassName = panelClass;
    panelWindowClass.hCursor =
        LoadCursorW(nullptr, MAKEINTRESOURCEW(IDC_ARROW_ID));
    panelWindowClass.hbrBackground = panelBrush_;

    if (!RegisterClassExW(&panelWindowClass) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        return false;
    }

    buttonHost_ = CreateWindowExW(
        WS_EX_TOOLWINDOW |
        WS_EX_TOPMOST |
        WS_EX_NOACTIVATE,
        hostClass,
        L"",
        WS_POPUP,
        GetSystemMetrics(SM_CXSCREEN) - BUTTON_HOST_WIDTH - 20,
        20,
        BUTTON_HOST_WIDTH,
        BUTTON_HEIGHT,
        nullptr,
        nullptr,
        instance_,
        this
    );

    if (buttonHost_ == nullptr)
        return false;

    settingsButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x2699",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0,
        0,
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        buttonHost_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SETTINGS_BUTTON)),
        instance_,
        nullptr
    );

    resetButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x21bb",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        RESET_BUTTON_X,
        0,
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        buttonHost_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RESET_BUTTON)),
        instance_,
        nullptr
    );

    exitHostButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x00D7",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        EXIT_BUTTON_X,
        0,
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        buttonHost_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EXIT_BUTTON)),
        instance_,
        nullptr
    );

    if (settingsButton_ == nullptr || resetButton_ == nullptr ||
        exitHostButton_ == nullptr)
    {
        Destroy();
        return false;
    }

    panel_ = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        panelClass,
        L"ChristmasDesktop - \x041d\x0430\x0441\x0442\x0440\x043e\x0439\x043a\x0438",
        WS_OVERLAPPED |
        WS_CAPTION |
        WS_SYSMENU |
        WS_MINIMIZEBOX,
        GetSystemMetrics(SM_CXSCREEN) - PANEL_WIDTH - 20,
        std::min(
            70,
            std::max(10, GetSystemMetrics(SM_CYSCREEN) - PANEL_HEIGHT - 20)
        ),
        PANEL_WIDTH,
        PANEL_HEIGHT,
        nullptr,
        nullptr,
        instance_,
        this
    );

    if (panel_ == nullptr)
    {
        Destroy();
        return false;
    }

    // Windows 11 / recent Windows 10: request a dark native title bar.
    const BOOL useDarkTitleBar = TRUE;
    DwmSetWindowAttribute(
        panel_, static_cast<DWORD>(20),
        &useDarkTitleBar, sizeof(useDarkTitleBar)
    );

    CreateControls();

    ShowWindow(buttonHost_, SW_SHOWNOACTIVATE);
    return true;
}

void SettingsPanel::CreateControls()
{
    HFONT font = static_cast<HFONT>(
        GetStockObject(DEFAULT_GUI_FONT)
    );

    auto label = [&](const wchar_t* text,
                     int x,
                     int y,
                     int width,
                     int height)
    {
        HWND control = CreateWindowExW(
            0,
            L"STATIC",
            text,
            WS_CHILD | WS_VISIBLE,
            x,
            y,
            width,
            height,
            panel_,
            nullptr,
            instance_,
            nullptr
        );

        SendMessageW(
            control,
            WM_SETFONT,
            reinterpret_cast<WPARAM>(font),
            TRUE
        );

        return control;
    };

    label(
        L"\x041d\x0430\x0441\x0442\x0440\x043e\x0439\x043a\x0438 \x044d\x0444\x0444\x0435\x043a\x0442\x043e\x0432",
        20,
        18,
        460,
        28
    );

    snowLabel_ = label(
        L"\x0421\x043d\x0435\x0433\x043e\x043f\x0430\x0434: 250",
        20,
        55,
        460,
        24
    );

    snowSlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20,
        80,
        460,
        30,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SNOW_SLIDER)),
        instance_,
        nullptr
    );

    SendMessageW(snowSlider_, TBM_SETRANGE, TRUE, MAKELONG(0, 500));
    SendMessageW(
        snowSlider_,
        TBM_SETPOS,
        TRUE,
        renderer_.GetSettings().snowAmount
    );

    windDirectionLabel_ = label(
        L"\x041d\x0430\x043f\x0440\x0430\x0432\x043b\x0435\x043d\x0438\x0435 \x043c\x0435\x0442\x0435\x043b\x0438: 0",
        20,
        120,
        220,
        24
    );

    windDirectionSlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20,
        145,
        220,
        30,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_WIND_DIRECTION_SLIDER)),
        instance_,
        nullptr
    );

    SendMessageW(windDirectionSlider_, TBM_SETRANGE, TRUE, MAKELONG(-90, 90));
    SendMessageW(
        windDirectionSlider_,
        TBM_SETPOS,
        TRUE,
        renderer_.GetSettings().windDirectionDegrees
    );

    windSpeedLabel_ = label(
        L"\x0421\x043a\x043e\x0440\x043e\x0441\x0442\x044c \x0432\x0435\x0442\x0440\x0430: 0%",
        260,
        120,
        220,
        24
    );

    windSpeedSlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        260,
        145,
        220,
        30,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_WIND_SPEED_SLIDER)),
        instance_,
        nullptr
    );

    SendMessageW(windSpeedSlider_, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(
        windSpeedSlider_,
        TBM_SETPOS,
        TRUE,
        renderer_.GetSettings().windSpeed
    );

    opacityLabel_ = label(
        L"\x041f\x0440\x043e\x0437\x0440\x0430\x0447\x043d\x043e\x0441\x0442\x044c \x044d\x0444\x0444\x0435\x043a\x0442\x043e\x0432: 100%",
        20,
        180,
        460,
        24
    );

    opacitySlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20,
        205,
        460,
        30,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_OPACITY_SLIDER)),
        instance_,
        nullptr
    );

    SendMessageW(opacitySlider_, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(
        opacitySlider_,
        TBM_SETPOS,
        TRUE,
        renderer_.GetSettings().effectOpacity
    );

    snowCheckBox_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x041f\x043e\x043a\x0430\x0437\x044b\x0432\x0430\x0442\x044c \x0441\x043d\x0435\x0433",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20,
        245,
        460,
        25,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SNOW_CHECKBOX)),
        instance_,
        nullptr
    );

    garlandCheckBox_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x041f\x043e\x043a\x0430\x0437\x044b\x0432\x0430\x0442\x044c \x0433\x0438\x0440\x043b\x044f\x043d\x0434\x0443",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20,
        272,
        460,
        25,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_GARLAND_CHECKBOX)),
        instance_,
        nullptr
    );

    snowGroundCheckBox_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x041f\x043e\x043a\x0430\x0437\x044b\x0432\x0430\x0442\x044c \x0441\x043d\x0435\x0436\x043d\x044b\x0439 \x043f\x043e\x043a\x0440\x043e\x0432",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20,
        299,
        460,
        25,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SNOW_GROUND_CHECKBOX)),
        instance_,
        nullptr
    );

    characterCheckBox_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x041f\x043e\x043a\x0430\u0437\u044b\u0432\u0430\u0442\u044c \x043f\x0435\x0440\x0441\x043e\x043d\x0430\x0436\x0430",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20,
        326,
        460,
        25,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_CHARACTER_CHECKBOX)),
        instance_,
        nullptr
    );

    SendMessageW(
        snowCheckBox_,
        BM_SETCHECK,
        renderer_.GetSettings().snowEnabled ? BST_CHECKED : BST_UNCHECKED,
        0
    );

    SendMessageW(
        garlandCheckBox_,
        BM_SETCHECK,
        renderer_.GetSettings().garlandEnabled ? BST_CHECKED : BST_UNCHECKED,
        0
    );

    SendMessageW(
        snowGroundCheckBox_,
        BM_SETCHECK,
        renderer_.GetSettings().snowGroundEnabled ? BST_CHECKED : BST_UNCHECKED,
        0
    );

    SendMessageW(
        characterCheckBox_,
        BM_SETCHECK,
        renderer_.GetSettings().characterEnabled ? BST_CHECKED : BST_UNCHECKED,
        0
    );

    treeCheckBox_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x041f\x043e\x043a\x0430\x0437\x044b\x0432\x0430\x0442\x044c \x043d\x043e\x0432\x043e\x0433\x043e\x0434\x043d\x044e\x044e \x0435\x043b\x044c",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20,
        690,
        460,
        25,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TREE_CHECKBOX)),
        instance_,
        nullptr
    );

    SendMessageW(
        treeCheckBox_,
        BM_SETCHECK,
        renderer_.GetSettings().treeEnabled ? BST_CHECKED : BST_UNCHECKED,
        0
    );

    treeXLabel_ = label(
        L"\x041f\x043e\x043b\x043e\x0436\x0435\x043d\x0438\x0435 \x0435\x043b\x0438 \x043f\x043e \x0433\x043e\x0440\x0438\x0437\x043e\x043d\x0442\x0430\x043b\x0438: 100% (\x0441\x043f\x0440\x0430\x0432\x0430)",
        20,
        720,
        460,
        24
    );

    treeXSlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20,
        745,
        460,
        30,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TREE_X_SLIDER)),
        instance_,
        nullptr
    );

    SendMessageW(treeXSlider_, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(
        treeXSlider_,
        TBM_SETPOS,
        TRUE,
        renderer_.GetSettings().treeXPosition
    );

    treeSizeLabel_ = label(
        L"\x0420\x0430\x0437\x043c\x0435\x0440 \x0435\x043b\x0438: 100%",
        20, 780, 460, 24
    );

    treeSizeSlider_ = CreateWindowExW(
        0, TRACKBAR_CLASSW, L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20, 805, 460, 30,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TREE_SIZE_SLIDER)),
        instance_, nullptr
    );

    SendMessageW(treeSizeSlider_, TBM_SETRANGE, TRUE, MAKELONG(50, 150));
    SendMessageW(
        treeSizeSlider_, TBM_SETPOS, TRUE,
        renderer_.GetSettings().treeSizePercent
    );

    treeDecorationsCheckBox_ = CreateWindowExW(
        0, L"BUTTON",
        L"\x041f\x043e\x043a\x0430\x0437\x044b\x0432\x0430\x0442\x044c \x0443\x043a\x0440\x0430\x0448\x0435\x043d\x0438\x044f \x0435\x043b\x0438",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 840, 460, 25, panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TREE_DECORATIONS_CHECKBOX)),
        instance_, nullptr
    );
    SendMessageW(
        treeDecorationsCheckBox_, BM_SETCHECK,
        renderer_.GetSettings().treeDecorationsEnabled ? BST_CHECKED : BST_UNCHECKED, 0
    );

    treeGarlandCheckBox_ = CreateWindowExW(
        0, L"BUTTON",
        L"\x041f\x043e\x043a\x0430\x0437\x044b\x0432\x0430\x0442\x044c \x0433\x0438\x0440\x043b\x044f\x043d\x0434\x0443 \x043d\x0430 \x0435\x043b\x0438",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 867, 460, 25, panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TREE_GARLAND_CHECKBOX)),
        instance_, nullptr
    );
    SendMessageW(
        treeGarlandCheckBox_, BM_SETCHECK,
        renderer_.GetSettings().treeGarlandEnabled ? BST_CHECKED : BST_UNCHECKED, 0
    );

    label(
        L"\x0420\x0435\x0436\x0438\x043c \x0433\x0438\x0440\x043b\x044f\x043d\x0434\x044b:",
        20,
        365,
        210,
        25
    );

    garlandModeCombo_ = CreateWindowExW(
        0,
        WC_COMBOBOXW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
        230,
        360,
        250,
        150,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_GARLAND_MODE)),
        instance_,
        nullptr
    );

    const wchar_t* modes[] =
    {
        L"\x0412\x044b\x043a\x043b\x044e\x0447\x0435\x043d\x0430",
        L"\x0421\x0442\x0430\x0442\x0438\x0447\x043d\x043e\x0435 \x0441\x0432\x0435\x0447\x0435\x043d\x0438\x0435",
        L"\x041f\x043b\x0430\x0432\x043d\x043e\x0435 \x0434\x044b\x0445\x0430\x043d\x0438\x0435",
        L"\x041c\x044f\x0433\x043a\x043e\x0435 \x043c\x0438\x0433\x0430\x043d\x0438\x0435",
        L"\x0411\x0435\x0433\x0443\x0449\x0430\x044f \x0432\x043e\x043b\x043d\x0430",
        L"\x041f\x043b\x0430\x0432\x043d\x043e\x0435 \x043f\x0435\x0440\x0435\x043b\x0438\x0432\x0430\x043d\x0438\x0435",
        L"\x0421\x043b\x0443\x0447\x0430\x0439\x043d\x043e\x0435 \x043c\x0435\x0440\x0446\x0430\x043d\x0438\x0435"
    };

    for (const auto* mode : modes)
    {
        SendMessageW(
            garlandModeCombo_,
            CB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(mode)
        );
    }

    SendMessageW(
        garlandModeCombo_,
        CB_SETCURSEL,
        renderer_.GetSettings().garlandMode,
        0
    );

    label(
        L"\x041f\x0430\x043b\x0438\x0442\x0440\x0430 \x043b\x0430\x043c\x043f\x043e\x0447\x0435\x043a:",
        20,
        400,
        210,
        25
    );

    garlandPaletteCombo_ = CreateWindowExW(
        0,
        WC_COMBOBOXW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
        230,
        395,
        250,
        150,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_GARLAND_PALETTE)),
        instance_,
        nullptr
    );

    const wchar_t* palettes[] =
    {
        L"\x041a\x043b\x0430\x0441\x0441\x0438\x0447\x0435\x0441\x043a\x0430\x044f",
        L"\x0422\x0451\x043f\x043b\x0430\x044f",
        L"\x041b\x0435\x0434\x044f\x043d\x0430\x044f",
        L"\x041a\x043e\x043d\x0444\x0435\x0442\x043d\x0430\x044f",
        L"\x0420\x0430\x0434\x0443\x0436\x043d\x0430\x044f",
        L"\x041a\x0440\x0430\x0441\x043d\x043e-\x0431\x0435\x043b\x0430\u044f"
    };

    for (const auto* palette : palettes)
    {
        SendMessageW(
            garlandPaletteCombo_,
            CB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(palette)
        );
    }

    SendMessageW(
        garlandPaletteCombo_,
        CB_SETCURSEL,
        renderer_.GetSettings().garlandPalette,
        0
    );

    label(
        L"\x0413\x0438\x0440\x043b\x044f\x043d\x0434\x0430",
        20,
        430,
        460,
        25
    );

    placeGarlandButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x0420\x0430\x0437\x0432\x0435\x0441\x0438 \x0433\x0438\x0440\x043b\x044f\x043d\x0434\x0443",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        20,
        455,
        220,
        35,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_PLACE_GARLAND)),
        instance_,
        nullptr
    );

    clearGarlandButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x0423\x0434\x0430\x043b\x0438\x0442\x044c \x0433\x0438\x0440\x043b\x044f\x043d\x0434\x0443",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        250,
        455,
        230,
        35,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_CLEAR_GARLAND)),
        instance_,
        nullptr
    );

    label(
        L"\x041f\x0435\x0440\x0441\x043e\x043d\x0430\u0436",
        20,
        500,
        460,
        25
    );

    editCharacterButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x0420\x0438\x0441\x043e\u0432\x0430\u0442\x044c / \x0438\x0437\x043c\x0435\x043d\x0438\x0442\x044c",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        20,
        525,
        220,
        35,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT_CHARACTER)),
        instance_,
        nullptr
    );

    deleteCharacterButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x0423\x0434\x0430\x043b\x0438\x0442\x044c \x043f\x0435\x0440\x0441\x043e\x043d\x0430\u0436\x0430",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        250,
        525,
        230,
        35,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DELETE_CHARACTER)),
        instance_,
        nullptr
    );

    characterSpeedLabel_ = label(
        L"\x0421\x043a\x043e\u0440\x043e\u0441\x0442\x044c \x043f\x0435\u0440\x0441\x043e\u043d\x0430\u0436\x0430: 90",
        20,
        575,
        460,
        25
    );

    characterSpeedSlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20,
        600,
        460,
        30,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_CHARACTER_SPEED_SLIDER)),
        instance_,
        nullptr
    );

    SendMessageW(
        characterSpeedSlider_,
        TBM_SETRANGE,
        TRUE,
        MAKELONG(10, 300)
    );

    SendMessageW(
        characterSpeedSlider_,
        TBM_SETPOS,
        TRUE,
        renderer_.GetSettings().characterSpeed
    );

    label(
        L"\x041f\x0435\u0440\u0441\x043e\u043d\x0430\u0436 \x0431\x0443\u0434\x0435\u0442 \x0431\x0435\u0433\x0430\u0442\x044c \x0438 \x043f\x043e\u0434\u043f\x0440\x044b\u0433\x0438\u0432\u0430\u0442\u044c \x043d\x0430\u0434 \x043f\x0430\u043d\u0435\u043b\u044c\u044e \x0437\x0430\u0434\u0430\u0447.",
        20,
        640,
        460,
        45
    );

    EnumChildWindows(
        panel_,
        [](HWND hwnd, LPARAM parameter)
        {
            auto* owner = reinterpret_cast<SettingsPanel*>(parameter);
            HFONT childFont = owner->panelFont_ != nullptr
                ? owner->panelFont_
                : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

            SendMessageW(
                hwnd,
                WM_SETFONT,
                reinterpret_cast<WPARAM>(childFont),
                TRUE
            );

            return TRUE;
        },
        reinterpret_cast<LPARAM>(this)
    );

    ApplySettings();
}

void SettingsPanel::ShowPanel()
{
    if (panel_ == nullptr)
        return;

    ApplySettings();

    SetWindowPos(
        panel_,
        HWND_TOPMOST,
        GetSystemMetrics(SM_CXSCREEN) - PANEL_WIDTH - 20,
        std::min(
            70,
            std::max(10, GetSystemMetrics(SM_CYSCREEN) - PANEL_HEIGHT - 20)
        ),
        PANEL_WIDTH,
        PANEL_HEIGHT,
        SWP_NOACTIVATE | SWP_SHOWWINDOW
    );

    ShowWindow(panel_, SW_SHOWNOACTIVATE);
    InstallOutsideClickHook();
}

void SettingsPanel::HidePanel()
{
    if (panel_ == nullptr)
        return;

    ApplySettings();
    ShowWindow(panel_, SW_HIDE);
    RemoveOutsideClickHook();
}

void SettingsPanel::InstallOutsideClickHook()
{
    if (outsideClickHook_ != nullptr)
        return;

    g_outsideClickOwner = this;
    outsideClickHook_ = SetWindowsHookExW(
        WH_MOUSE_LL, MouseHookProc, instance_, 0
    );
}

void SettingsPanel::RemoveOutsideClickHook()
{
    if (outsideClickHook_ != nullptr)
    {
        UnhookWindowsHookEx(outsideClickHook_);
        outsideClickHook_ = nullptr;
    }
    if (g_outsideClickOwner == this)
        g_outsideClickOwner = nullptr;
}

void SettingsPanel::ApplySettings()
{
    if (
        snowSlider_ == nullptr ||
        windDirectionSlider_ == nullptr ||
        windSpeedSlider_ == nullptr ||
        opacitySlider_ == nullptr ||
        snowCheckBox_ == nullptr ||
        garlandCheckBox_ == nullptr ||
        snowGroundCheckBox_ == nullptr ||
        characterCheckBox_ == nullptr ||
        treeCheckBox_ == nullptr ||
        treeXSlider_ == nullptr ||
        treeSizeSlider_ == nullptr ||
        treeDecorationsCheckBox_ == nullptr ||
        treeGarlandCheckBox_ == nullptr ||
        garlandModeCombo_ == nullptr ||
        garlandPaletteCombo_ == nullptr ||
        characterSpeedSlider_ == nullptr)
    {
        return;
    }

    RenderSettings settings = renderer_.GetSettings();

    settings.snowAmount = static_cast<int>(
        SendMessageW(snowSlider_, TBM_GETPOS, 0, 0)
    );

    settings.windDirectionDegrees = static_cast<int>(
        SendMessageW(windDirectionSlider_, TBM_GETPOS, 0, 0)
    );

    settings.windSpeed = static_cast<int>(
        SendMessageW(windSpeedSlider_, TBM_GETPOS, 0, 0)
    );

    settings.effectOpacity = static_cast<int>(
        SendMessageW(opacitySlider_, TBM_GETPOS, 0, 0)
    );

    settings.snowEnabled =
        SendMessageW(snowCheckBox_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    settings.garlandEnabled =
        SendMessageW(garlandCheckBox_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    settings.snowGroundEnabled =
        SendMessageW(snowGroundCheckBox_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    settings.characterEnabled =
        SendMessageW(characterCheckBox_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    settings.treeEnabled =
        SendMessageW(treeCheckBox_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    settings.treeXPosition = static_cast<int>(
        SendMessageW(treeXSlider_, TBM_GETPOS, 0, 0)
    );

    settings.treeSizePercent = static_cast<int>(
        SendMessageW(treeSizeSlider_, TBM_GETPOS, 0, 0)
    );

    settings.treeDecorationsEnabled =
        SendMessageW(treeDecorationsCheckBox_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    settings.treeGarlandEnabled =
        SendMessageW(treeGarlandCheckBox_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    settings.garlandMode = static_cast<int>(
        SendMessageW(garlandModeCombo_, CB_GETCURSEL, 0, 0)
    );

    settings.garlandPalette = static_cast<int>(
        SendMessageW(garlandPaletteCombo_, CB_GETCURSEL, 0, 0)
    );

    settings.characterSpeed = static_cast<int>(
        SendMessageW(characterSpeedSlider_, TBM_GETPOS, 0, 0)
    );

    settings.windDirectionDegrees =
        std::clamp(settings.windDirectionDegrees, -90, 90);
    settings.windSpeed =
        std::clamp(settings.windSpeed, 0, 100);
    settings.treeXPosition =
        std::clamp(settings.treeXPosition, 0, 100);
    settings.treeSizePercent =
        std::clamp(settings.treeSizePercent, 50, 150);

    if (settings.garlandMode < 0)
        settings.garlandMode = 0;

    if (settings.garlandPalette < 0)
        settings.garlandPalette = 0;

    renderer_.SetSettings(settings);

    wchar_t text[128]{};

    wsprintfW(
        text,
        L"\x0421\x043d\x0435\x0433\x043e\x043f\x0430\x0434: %d",
        settings.snowAmount
    );
    SetWindowTextW(snowLabel_, text);

    wsprintfW(
        text,
        L"\x041d\x0430\x043f\x0440\x0430\x0432\x043b\x0435\x043d\x0438\x0435 \x043c\x0435\x0442\x0435\x043b\x0438: %d\x00B0",
        settings.windDirectionDegrees
    );
    SetWindowTextW(windDirectionLabel_, text);

    wsprintfW(
        text,
        L"\x0421\x043a\x043e\x0440\x043e\x0441\x0442\x044c \x0432\x0435\x0442\x0440\x0430: %d%%",
        settings.windSpeed
    );
    SetWindowTextW(windSpeedLabel_, text);

    wsprintfW(
        text,
        L"\x041f\x0440\x043e\u0437\u0440\u0430\u0447\u043d\u043e\u0441\u0442\u044c \x044d\x0444\x0444\x0435\x043a\x0442\u043e\u0432: %d%%",
        settings.effectOpacity
    );
    SetWindowTextW(opacityLabel_, text);

    wsprintfW(
        text,
        L"\x0421\x043a\x043e\u0440\u043e\u0441\x0442\u044c \x043f\x0435\u0440\u0441\x043e\u043d\x0430\u0436\x0430: %d",
        settings.characterSpeed
    );
    SetWindowTextW(characterSpeedLabel_, text);

    const wchar_t* treeSide =
        settings.treeXPosition < 45
            ? L" (\x0441\x043b\x0435\x0432\x0430)"
            : settings.treeXPosition > 55
                ? L" (\x0441\x043f\x0440\x0430\x0432\x0430)"
                : L" (\x043f\x043e \x0446\x0435\x043d\x0442\x0440\x0443)";

    wsprintfW(
        text,
        L"\x041f\x043e\x043b\x043e\x0436\x0435\x043d\x0438\x0435 \x0435\x043b\x0438: %d%%%s",
        settings.treeXPosition,
        treeSide
    );
    SetWindowTextW(treeXLabel_, text);

    wsprintfW(
        text,
        L"\x0420\x0430\x0437\x043c\x0435\u0440 \x0435\x043b\u0438: %d%%",
        settings.treeSizePercent
    );
    SetWindowTextW(treeSizeLabel_, text);
}

void SettingsPanel::OpenCharacterEditor()
{
    ApplySettings();
    HidePanel();
    characterEditor_.Show();
}

void SettingsPanel::DeleteCharacter()
{
    renderer_.SetCharacterPixels(
        std::vector<std::uint8_t>(
            static_cast<std::size_t>(64 * 64 * 4),
            0
        )
    );

    renderer_.SetCharacterCreated(false);
    renderer_.SaveState();
}

void SettingsPanel::RestartApplication()
{
    renderer_.SaveState();

    wchar_t executablePath[MAX_PATH]{};

    const DWORD length = GetModuleFileNameW(
        nullptr,
        executablePath,
        MAX_PATH
    );

    if (length == 0 || length >= MAX_PATH)
        return;

    SHELLEXECUTEINFOW executeInfo{};
    executeInfo.cbSize = sizeof(executeInfo);
    executeInfo.fMask = SEE_MASK_NOCLOSEPROCESS;
    executeInfo.lpFile = executablePath;
    executeInfo.nShow = SW_SHOWNORMAL;

    if (ShellExecuteExW(&executeInfo))
    {
        ExitProcess(0);
    }
}

void SettingsPanel::ExitApplication()
{
    renderer_.SaveState();
    PostQuitMessage(0);
}

void SettingsPanel::Destroy()
{
    RemoveOutsideClickHook();
    characterEditor_.Destroy();

    if (panel_ != nullptr)
    {
        DestroyWindow(panel_);
        panel_ = nullptr;
    }

    if (buttonHost_ != nullptr)
    {
        DestroyWindow(buttonHost_);
        buttonHost_ = nullptr;
        settingsButton_ = nullptr;
        resetButton_ = nullptr;
        exitHostButton_ = nullptr;
    }

    if (panelBrush_ != nullptr)
    {
        DeleteObject(panelBrush_);
        panelBrush_ = nullptr;
    }
    if (panelFont_ != nullptr)
    {
        DeleteObject(panelFont_);
        panelFont_ = nullptr;
    }
}

LRESULT CALLBACK SettingsPanel::MouseHookProc(
    int code, WPARAM wParam, LPARAM lParam)
{
    if (code == HC_ACTION && g_outsideClickOwner != nullptr &&
        (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN ||
         wParam == WM_MBUTTONDOWN))
    {
        auto* owner = g_outsideClickOwner;
        const auto* mouse = reinterpret_cast<const MSLLHOOKSTRUCT*>(lParam);
        RECT panelRect{};
        RECT hostRect{};
        if (owner->panel_ != nullptr && IsWindowVisible(owner->panel_))
        {
            GetWindowRect(owner->panel_, &panelRect);
            if (owner->buttonHost_ != nullptr)
                GetWindowRect(owner->buttonHost_, &hostRect);

            const POINT point = mouse->pt;
            const bool insidePanel = PtInRect(&panelRect, point) != FALSE;
            const bool insideToolbar = owner->buttonHost_ != nullptr &&
                PtInRect(&hostRect, point) != FALSE;

            if (!insidePanel && !insideToolbar)
                owner->HidePanel();
        }
    }

    return CallNextHookEx(
        g_outsideClickOwner != nullptr
            ? g_outsideClickOwner->outsideClickHook_
            : nullptr,
        code, wParam, lParam
    );
}

LRESULT CALLBACK SettingsPanel::HostWindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    auto* self = reinterpret_cast<SettingsPanel*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<SettingsPanel*>(createStruct->lpCreateParams);

        SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(self)
        );
    }

    if (self != nullptr)
    {
        if (message == WM_COMMAND)
        {
            const int id = LOWORD(wParam);

            if (id == ID_SETTINGS_BUTTON)
            {
                if (self->panel_ != nullptr && IsWindowVisible(self->panel_))
                    self->HidePanel();
                else
                    self->ShowPanel();
                return 0;
            }

            if (id == ID_EXIT_BUTTON)
            {
                self->ExitApplication();
                return 0;
            }

            if (id == ID_RESET_BUTTON)
            {
                self->RestartApplication();
                return 0;
            }
        }

        if (message == WM_DRAWITEM)
        {
            DrawStyledButton(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
            return TRUE;
        }

        if (message == WM_ERASEBKGND)
        {
            RECT rect{};
            GetClientRect(hwnd, &rect);
            FillRect(reinterpret_cast<HDC>(wParam), &rect, self->panelBrush_);
            return 1;
        }

        if (message == WM_MOUSEACTIVATE)
            return MA_NOACTIVATE;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT CALLBACK SettingsPanel::PanelWindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    auto* self = reinterpret_cast<SettingsPanel*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<SettingsPanel*>(createStruct->lpCreateParams);

        SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(self)
        );
    }

    if (self != nullptr)
    {
        if (message == WM_DRAWITEM)
        {
            DrawStyledButton(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
            return TRUE;
        }

        if (message == WM_CTLCOLORSTATIC || message == WM_CTLCOLORBTN ||
            message == WM_CTLCOLOREDIT || message == WM_CTLCOLORLISTBOX)
        {
            HDC dc = reinterpret_cast<HDC>(wParam);
            SetTextColor(dc, PANEL_TEXT);
            SetBkColor(dc, PANEL_BG);
            SetBkMode(dc, TRANSPARENT);
            return reinterpret_cast<LRESULT>(self->panelBrush_);
        }

        if (message == WM_ERASEBKGND)
        {
            RECT rect{};
            GetClientRect(hwnd, &rect);
            FillRect(reinterpret_cast<HDC>(wParam), &rect, self->panelBrush_);
            return 1;
        }

        switch (message)
        {
        case WM_COMMAND:
        {
            const int id = LOWORD(wParam);

            if (
                id == ID_SNOW_CHECKBOX ||
                id == ID_GARLAND_CHECKBOX ||
                id == ID_SNOW_GROUND_CHECKBOX ||
                id == ID_CHARACTER_CHECKBOX ||
                id == ID_TREE_CHECKBOX ||
                id == ID_TREE_DECORATIONS_CHECKBOX ||
                id == ID_TREE_GARLAND_CHECKBOX)
            {
                self->ApplySettings();
                return 0;
            }

            if (
                id == ID_GARLAND_MODE ||
                id == ID_GARLAND_PALETTE)
            {
                if (HIWORD(wParam) == CBN_SELCHANGE)
                {
                    self->ApplySettings();
                    return 0;
                }
            }

            if (id == ID_PLACE_GARLAND)
            {
                self->ApplySettings();
                self->renderer_.BeginGarlandPlacement();
                self->HidePanel();
                return 0;
            }

            if (id == ID_CLEAR_GARLAND)
            {
                self->renderer_.ClearGarland();
                return 0;
            }

            if (id == ID_EDIT_CHARACTER)
            {
                self->OpenCharacterEditor();
                return 0;
            }

            if (id == ID_DELETE_CHARACTER)
            {
                self->DeleteCharacter();
                return 0;
            }

            if (id == ID_EXIT_BUTTON)
            {
                self->ExitApplication();
                return 0;
            }

            break;
        }

        case WM_HSCROLL:
            self->ApplySettings();
            return 0;

        case WM_CLOSE:
            self->HidePanel();
            return 0;

        case WM_MOUSEACTIVATE:
            return MA_ACTIVATE;
        }
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

#endif
