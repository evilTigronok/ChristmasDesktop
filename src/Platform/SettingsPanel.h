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

    static LRESULT CALLBACK MouseHookProc(int code, WPARAM wParam, LPARAM lParam);

    static LRESULT CALLBACK PanelWindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    void ShowPanel();
    void HidePanel();
    void InstallOutsideClickHook();
    void RemoveOutsideClickHook();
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
    HWND exitHostButton_ = nullptr;

    HWND panel_ = nullptr;

    HWND snowSlider_ = nullptr;
    HWND windDirectionSlider_ = nullptr;
    HWND windSpeedSlider_ = nullptr;
    HWND opacitySlider_ = nullptr;
    HWND characterSpeedSlider_ = nullptr;
    HWND treeXSlider_ = nullptr;
    HWND treeSizeSlider_ = nullptr;

    HWND snowLabel_ = nullptr;
    HWND windDirectionLabel_ = nullptr;
    HWND windSpeedLabel_ = nullptr;
    HWND opacityLabel_ = nullptr;
    HWND characterSpeedLabel_ = nullptr;
    HWND treeXLabel_ = nullptr;
    HWND treeSizeLabel_ = nullptr;

    HWND snowCheckBox_ = nullptr;
    HWND garlandCheckBox_ = nullptr;
    HWND snowGroundCheckBox_ = nullptr;
    HWND characterCheckBox_ = nullptr;
    HWND treeCheckBox_ = nullptr;
    HWND treeDecorationsCheckBox_ = nullptr;
    HWND treeGarlandCheckBox_ = nullptr;

    HWND garlandModeCombo_ = nullptr;
    HWND garlandPaletteCombo_ = nullptr;

    HWND placeGarlandButton_ = nullptr;
    HWND clearGarlandButton_ = nullptr;

    HWND editCharacterButton_ = nullptr;
    HWND deleteCharacterButton_ = nullptr;

    HHOOK outsideClickHook_ = nullptr;
    HBRUSH panelBrush_ = nullptr;
    HFONT panelFont_ = nullptr;
};

#endif
