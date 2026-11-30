#pragma once

#ifdef _WIN32

#include <windows.h>

#include "../Renderer/CharacterEditor.h"

class Renderer;

class SettingsPanel
{
public:
    explicit SettingsPanel(Renderer& renderer);
    ~SettingsPanel();

    bool Create();
    void Destroy();

private:
    static LRESULT CALLBACK HostWindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    static LRESULT CALLBACK PanelWindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    void ShowPanel();
    void HidePanel();
    void CreateControls();
    void ApplySettings();
    void RestartApplication();
    void ExitApplication();
    void OpenCharacterEditor();
    void DeleteCharacter();

    Renderer& renderer_;
    CharacterEditor characterEditor_;

    HINSTANCE instance_ = nullptr;

    HWND buttonHost_ = nullptr;
    HWND settingsButton_ = nullptr;
    HWND resetButton_ = nullptr;

    HWND panel_ = nullptr;

    HWND snowSlider_ = nullptr;
    HWND opacitySlider_ = nullptr;
    HWND characterSpeedSlider_ = nullptr;

    HWND snowLabel_ = nullptr;
    HWND opacityLabel_ = nullptr;
    HWND characterSpeedLabel_ = nullptr;

    HWND snowCheckBox_ = nullptr;
    HWND garlandCheckBox_ = nullptr;
    HWND snowGroundCheckBox_ = nullptr;
    HWND characterCheckBox_ = nullptr;

    HWND garlandModeCombo_ = nullptr;
    HWND garlandPaletteCombo_ = nullptr;

    HWND placeGarlandButton_ = nullptr;
    HWND clearGarlandButton_ = nullptr;

    HWND editCharacterButton_ = nullptr;
    HWND deleteCharacterButton_ = nullptr;
};

#endif
