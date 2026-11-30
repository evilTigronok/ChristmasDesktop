# ChristmasDesktop

Стартовый проект ChristmasDesktop на C++20 + SDL3 + CMake.

## Что требуется

- Visual Studio 2022
- Desktop development with C++
- MSVC v143
- Windows 10/11
- CMake
- Git
- Интернет при первом запуске (SDL3 скачивается автоматически)

## Быстрый запуск

Вариант 1:

1. Распаковать архив.
2. Открыть папку `ChristmasDesktop` в Visual Studio 2022.
3. Visual Studio автоматически увидит `CMakePresets.json`.
4. Выбрать конфигурацию `windows-debug`.
5. Нажать Ctrl+Shift+B.
6. Нажать Ctrl+F5.

Вариант 2:

Запустить `BuildAndRun.bat`.

Он сам:
- конфигурирует CMake с генератором Visual Studio 17 2022;
- собирает Debug x64;
- запускает приложение.

SDL3 3.4.20 используется как внешняя зависимость и скачивается CMake автоматически.
