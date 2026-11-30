#include "Platform/SettingsPanel.h"
#include "Platform/WindowsOverlay.h"
#include "Renderer/Renderer.h"

#include <windows.h>

#include <chrono>
#include <thread>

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

    WindowsOverlay overlay;

    if (!overlay.Create())
    {
        return 1;
    }

    const int width =
        GetSystemMetrics(SM_CXSCREEN);

    const int height =
        GetSystemMetrics(SM_CYSCREEN);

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

    bool running = true;

    auto previousTime =
        std::chrono::steady_clock::now();

    while (running)
    {
        MSG message{};

        while (PeekMessageW(
            &message,
            nullptr,
            0,
            0,
            PM_REMOVE))
        {
            if (message.message == WM_QUIT)
            {
                running = false;
                break;
            }

            TranslateMessage(
                &message
            );

            DispatchMessageW(
                &message
            );
        }

        if (!running)
            break;

        const auto currentTime =
            std::chrono::steady_clock::now();

        const float deltaTime =
            std::chrono::duration<float>(
                currentTime -
                previousTime
            ).count();

        previousTime =
            currentTime;

        const float clampedDeltaTime =
            (deltaTime > 0.05f)
            ? 0.05f
            : deltaTime;

        renderer.Render(
            clampedDeltaTime
        );

        overlay.Render(
            renderer.GetPixels()
        );

        std::this_thread::sleep_for(
            std::chrono::milliseconds(16)
        );
    }

    renderer.SaveState();

    settingsPanel.Destroy();
    overlay.Destroy();

    return 0;
}