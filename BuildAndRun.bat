@echo off
setlocal
cd /d "%~dp0"

echo ==========================================
echo        ChristmasDesktop - build
echo ==========================================
echo.

where cmake >nul 2>&1
if errorlevel 1 (
    echo ERROR: CMake not found.
    echo Open "Developer Command Prompt for VS 2022"
    echo or install CMake tools in Visual Studio.
    pauseè
    exit /b 1
)

echo [1/2] Configuring...
cmake --preset windows-debug
if errorlevel 1 (
    echo.
    echo CMake configuration failed.
    pause
    exit /b 1
)

echo.
echo [2/2] Building...
cmake --build --preset windows-debug
if errorlevel 1 (
    echo.
    echo Build failed.
    pause
    exit /b 1
)

echo.
echo Starting ChristmasDesktop...
echo.

start "" "%~dp0out\build\windows-debug\Debug\ChristmasDesktop.exe"

exit /b 0
