#include "Application.h"

#include "Platform/WindowsWindow.h"

#include <iostream>

Application::Application() = default;

Application::~Application()
{
    if (m_window)
    {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }

    SDL_Quit();
}

bool Application::initialize()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::cerr << "SDL_Init failed: "
            << SDL_GetError()
            << '\n';

        return false;
    }

    m_window = SDL_CreateWindow(
        "Christmas Desktop",
        1280,
        720,
        SDL_WINDOW_OPENGL
    );

    if (!m_window)
    {
        std::cerr << "SDL_CreateWindow failed: "
            << SDL_GetError()
            << '\n';

        SDL_Quit();

        return false;
    }

#ifdef _WIN32
    if (!WindowsWindow::initialize(m_window))
    {
        std::cerr << "WindowsWindow initialization failed.\n";
        return false;
    }
#endif

    m_running = true;

    return true;
}

void Application::processEvents()
{
    SDL_Event event{};

    while (SDL_PollEvent(&event))
    {
        switch (event.type)
        {
        case SDL_EVENT_QUIT:
            m_running = false;
            break;

        case SDL_EVENT_KEY_DOWN:

            if (event.key.key == SDLK_ESCAPE)
            {
                m_running = false;
            }

            break;

        default:
            break;
        }
    }
}

void Application::run()
{
    while (m_running)
    {
        processEvents();

        SDL_Delay(16);
    }
}