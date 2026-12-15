cmake_minimum_required(VERSION 3.21)

project(ChristmasDesktop
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# =========================================================
# Общие исходные файлы
# =========================================================

set(COMMON_SOURCES
    src/Core/Settings.h
    src/Core/InputState.h
    src/Core/Persistence.h
    src/Core/Persistence.cpp

    src/Core/RenderLoop.h
    src/Core/RenderLoop.cpp

    src/Platform/IOverlay.h
    src/Platform/IInput.h
    src/Platform/IEventPump.h

    src/Renderer/Renderer.h
    src/Renderer/Renderer.cpp
    src/Renderer/TreeSystem.h
    src/Renderer/TreeSystem.cpp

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
)

# =========================================================
# Windows
# =========================================================

set(WINDOWS_SOURCES
    src/main.cpp

    src/Platform/WindowsOverlay.h
    src/Platform/WindowsOverlay.cpp

    src/Platform/WindowsInput.h
    src/Platform/WindowsInput.cpp

    src/Platform/WindowsEventPump.h
    src/Platform/WindowsEventPump.cpp

    src/Platform/SettingsPanel.h
    src/Platform/SettingsPanel.cpp

    src/Renderer/CharacterEditor.h
    src/Renderer/CharacterEditor.cpp
)

# =========================================================
# Linux X11
# =========================================================

set(LINUX_SOURCES
    src/main_linux.cpp

    src/Platform/LinuxOverlay.h
    src/Platform/LinuxOverlay.cpp
    src/Platform/LinuxControlPanel.h
    src/Platform/LinuxControlPanel.cpp
    src/Platform/LinuxCharacterEditor.h
    src/Platform/LinuxCharacterEditor.cpp

    src/Platform/LinuxInput.h
    src/Platform/LinuxInput.cpp

    src/Platform/LinuxEventPump.h
    src/Platform/LinuxEventPump.cpp

    src/Platform/ISurfaceProvider.h
    src/Platform/LinuxSurfaceProvider.h
    src/Platform/LinuxSurfaceProvider.cpp
)

# =========================================================
# Выбор платформы
# =========================================================

if (WIN32)
    add_executable(ChristmasDesktop WIN32
        ${COMMON_SOURCES}
        ${WINDOWS_SOURCES}
    )
    target_include_directories(ChristmasDesktop
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

    target_link_libraries(ChristmasDesktop
        PRIVATE
            user32
            gdi32
            comctl32
            shell32
    )

    target_compile_definitions(ChristmasDesktop
        PRIVATE
            NOMINMAX
            WIN32_LEAN_AND_MEAN
            UNICODE
            _UNICODE
    )

elseif (APPLE)
    message(FATAL_ERROR
        "macOS backend is not implemented yet."
    )

elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(X11 REQUIRED)

    if (NOT X11_Xrender_FOUND OR NOT X11_Xext_FOUND)
        message(FATAL_ERROR
            "ChristmasDesktop Linux backend requires XRender and XShape (Xext)."
        )
    endif()

    add_executable(ChristmasDesktop
        ${COMMON_SOURCES}
        ${LINUX_SOURCES}
    )
    target_include_directories(ChristmasDesktop
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

    target_link_libraries(ChristmasDesktop
        PRIVATE
            X11::X11
            X11::Xrender
            X11::Xext
    )

    # Установка Linux-приложения и интеграция с меню рабочего стола.
    include(GNUInstallDirs)

    install(TARGETS ChristmasDesktop
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(FILES
        packaging/linux/christmasdesktop.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )

    install(FILES
        packaging/linux/christmasdesktop.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )

else ()
    message(FATAL_ERROR
        "Unsupported operating system: ${CMAKE_SYSTEM_NAME}"
    )
endif()
