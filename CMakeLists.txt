cmake_minimum_required(VERSION 3.21)

project(ChristmasDesktop
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Для Windows собираем приложение без консольного окна.
if (WIN32)
    set(CMAKE_WIN32_EXECUTABLE ON)
endif()

# Чтобы итоговый Windows .exe не зависел от отдельного SDL3.dll.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)

include(FetchContent)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.20
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(SDL3)

add_executable(ChristmasDesktop WIN32
    src/main.cpp

    src/Core/Settings.h
    src/Core/Persistence.h
    src/Core/Persistence.cpp

    src/Platform/WindowsOverlay.h
    src/Platform/WindowsOverlay.cpp
    src/Platform/SettingsPanel.h
    src/Platform/SettingsPanel.cpp

    src/Renderer/Renderer.h
    src/Renderer/Renderer.cpp
    src/Renderer/SnowSystem.h
    src/Renderer/SnowSystem.cpp
    src/Renderer/SnowGroundSystem.h
    src/Renderer/SnowGroundSystem.cpp
    src/Renderer/SnowSurfaceSystem.h
    src/Renderer/SnowSurfaceSystem.cpp
    src/Renderer/GarlandSystem.h
    src/Renderer/GarlandSystem.cpp
    src/Renderer/CharacterSystem.h
    src/Renderer/CharacterSystem.cpp
    src/Renderer/CharacterEditor.h
    src/Renderer/CharacterEditor.cpp
)

target_link_libraries(ChristmasDesktop
    PRIVATE
        SDL3::SDL3
        user32
        gdi32
        comctl32
        shell32
)

if (WIN32)
    target_compile_definitions(ChristmasDesktop
        PRIVATE
            NOMINMAX
            WIN32_LEAN_AND_MEAN
            UNICODE
            _UNICODE
    )
endif()
