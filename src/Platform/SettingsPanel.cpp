#include "SettingsPanel.h"

#ifdef _WIN32

#include "../Renderer/Renderer.h"

#include <commctrl.h>
#include <shellapi.h>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")

namespace
{
    constexpr int BUTTON_WIDTH = 48;
    constexpr int BUTTON_HEIGHT = 48;
    constexpr int BUTTON_HOST_WIDTH = 104;

    constexpr int PANEL_WIDTH = 520;
    constexpr int PANEL_HEIGHT = 760;

    constexpr int ID_SETTINGS_BUTTON = 1001;
    constexpr int ID_RESET_BUTTON = 1002;
    constexpr int ID_EXIT_BUTTON = 1003;

    constexpr int ID_SNOW_SLIDER = 2001;
    constexpr int ID_OPACITY_SLIDER = 2002;
    constexpr int ID_CHARACTER_SPEED_SLIDER = 2003;

    constexpr int ID_SNOW_CHECKBOX = 3001;
    constexpr int ID_GARLAND_CHECKBOX = 3002;
    constexpr int ID_SNOW_GROUND_CHECKBOX = 3003;
    constexpr int ID_CHARACTER_CHECKBOX = 3004;

    constexpr int ID_GARLAND_MODE = 4001;
    constexpr int ID_GARLAND_PALETTE = 4002;

    constexpr int ID_PLACE_GARLAND = 5001;
    constexpr int ID_CLEAR_GARLAND = 5002;

    constexpr int ID_EDIT_CHARACTER = 6001;
    constexpr int ID_DELETE_CHARACTER = 6002;

    constexpr int RESET_BUTTON_X = 52;
    constexpr int IDC_ARROW_ID = 32512;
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
    panelWindowClass.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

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
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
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
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        RESET_BUTTON_X,
        0,
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        buttonHost_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RESET_BUTTON)),
        instance_,
        nullptr
    );

    if (settingsButton_ == nullptr || resetButton_ == nullptr)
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
        70,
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

    opacityLabel_ = label(
        L"\x041f\x0440\x043e\x0437\x0440\x0430\x0447\x043d\x043e\x0441\x0442\x044c \x044d\x0444\x0444\x0435\x043a\x0442\x043e\x0432: 100%",
        20,
        120,
        460,
        24
    );

    opacitySlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20,
        145,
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
        190,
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
        220,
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
        250,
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
        280,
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

    label(
        L"\x0420\x0435\x0436\x0438\x043c \x0433\x0438\x0440\x043b\x044f\x043d\x0434\x044b:",
        20,
        320,
        210,
        25
    );

    garlandModeCombo_ = CreateWindowExW(
        0,
        WC_COMBOBOXW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
        230,
        315,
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
        355,
        210,
        25
    );

    garlandPaletteCombo_ = CreateWindowExW(
        0,
        WC_COMBOBOXW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
        230,
        350,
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
        390,
        460,
        25
    );

    placeGarlandButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x0420\x0430\x0437\x0432\x0435\x0441\x0438 \x0433\x0438\x0440\x043b\x044f\x043d\x0434\x0443",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        20,
        420,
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
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        250,
        420,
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
        470,
        460,
        25
    );

    editCharacterButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x0420\x0438\x0441\x043e\u0432\x0430\u0442\x044c / \x0438\x0437\x043c\x0435\x043d\x0438\x0442\x044c",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        20,
        500,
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
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        250,
        500,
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
        550,
        460,
        25
    );

    characterSpeedSlider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        20,
        575,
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
        620,
        460,
        45
    );

    HWND exitButton = CreateWindowExW(
        0,
        L"BUTTON",
        L"\x0417\x0430\u0432\u0435\u0440\u0448\u0438\x0442\x044c \x043f\x0440\x043e\u0433\u0440\u0430\u043c\u043c\u0443",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        20,
        675,
        460,
        40,
        panel_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EXIT_BUTTON)),
        instance_,
        nullptr
    );

    EnumChildWindows(
        panel_,
        [](HWND hwnd, LPARAM)
        {
            HFONT childFont = static_cast<HFONT>(
                GetStockObject(DEFAULT_GUI_FONT)
            );

            SendMessageW(
                hwnd,
                WM_SETFONT,
                reinterpret_cast<WPARAM>(childFont),
                TRUE
            );

            return TRUE;
        },
        0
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
        70,
        PANEL_WIDTH,
        PANEL_HEIGHT,
        SWP_NOACTIVATE | SWP_SHOWWINDOW
    );

    ShowWindow(panel_, SW_SHOWNOACTIVATE);
}

void SettingsPanel::HidePanel()
{
    if (panel_ == nullptr)
        return;

    ApplySettings();
    ShowWindow(panel_, SW_HIDE);
}

void SettingsPanel::ApplySettings()
{
    if (
        snowSlider_ == nullptr ||
        opacitySlider_ == nullptr ||
        snowCheckBox_ == nullptr ||
        garlandCheckBox_ == nullptr ||
        snowGroundCheckBox_ == nullptr ||
        characterCheckBox_ == nullptr ||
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

    settings.garlandMode = static_cast<int>(
        SendMessageW(garlandModeCombo_, CB_GETCURSEL, 0, 0)
    );

    settings.garlandPalette = static_cast<int>(
        SendMessageW(garlandPaletteCombo_, CB_GETCURSEL, 0, 0)
    );

    settings.characterSpeed = static_cast<int>(
        SendMessageW(characterSpeedSlider_, TBM_GETPOS, 0, 0)
    );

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
    }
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
                self->ShowPanel();
                return 0;
            }

            if (id == ID_RESET_BUTTON)
            {
                self->RestartApplication();
                return 0;
            }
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
        switch (message)
        {
        case WM_COMMAND:
        {
            const int id = LOWORD(wParam);

            if (
                id == ID_SNOW_CHECKBOX ||
                id == ID_GARLAND_CHECKBOX ||
                id == ID_SNOW_GROUND_CHECKBOX ||
                id == ID_CHARACTER_CHECKBOX)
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
