#include "Platform/SettingsPanel.h"
#include "Platform/WindowsOverlay.h"
#include "Platform/WindowsInput.h"
#include "Core/RenderLoop.h"

#include "Platform/WindowsEventPump.h"
#include "Renderer/Renderer.h"

#include <windows.h>


int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    PWSTR pCmdLine,
    int nCmdShow)
{
    (void)hInstance;
    (void)hPrevInstance;
    (void)pCmdLine;
    (void)nCmdShow;

    WindowsOverlay windowsOverlay;
    IOverlay& overlay = windowsOverlay;

    WindowsInput windowsInput;
    IInput& input = windowsInput;

    if (!overlay.Create())
    {
        return 1;
    }

    const int width = overlay.GetWidth();
    const int height = overlay.GetHeight();

    Renderer renderer;

    // Загружаем сохранённое состояние
    // до инициализации систем.
    renderer.LoadState();

    if (!renderer.Initialize(
        width,
        height))
    {
        overlay.Destroy();
        return 1;
    }

    SettingsPanel settingsPanel(
        renderer
    );

    if (!settingsPanel.Create())
    {
        overlay.Destroy();
        return 1;
    }

    overlay.Show();

    WindowsEventPump eventPump;
    RenderLoop renderLoop;

    renderLoop.Run(
        renderer,
        overlay,
        input,
        eventPump
    );

    renderer.SaveState();

    settingsPanel.Destroy();
    overlay.Destroy();

    return 0;
}