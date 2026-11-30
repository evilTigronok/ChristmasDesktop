#include "SnowSurfaceSystem.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cwchar>
#include <vector>

namespace
{
    constexpr float SURFACE_SCAN_INTERVAL = 0.20f;

    // Snow may start accumulating on a window only after
    // it has remained stationary for this amount of time.
    constexpr float SURFACE_SETTLE_DELAY = 1.0f;

    // How quickly the visual surface catches up with a moved window.
    constexpr float SURFACE_POSITION_SMOOTHING = 12.0f;

    // Soft clipping zone at the left/right edge of a window.
    constexpr int SURFACE_EDGE_FADE = 10;

    // Keep a small safety margin inside the actual window frame.
    constexpr int SURFACE_EDGE_MARGIN = 4;

    // Cursor does not have to touch the exact snow crest.
    constexpr float CURSOR_SHAKE_VERTICAL_TOLERANCE = 90.0f;

    constexpr float SNOW_ACCUMULATION_SPEED = 1.0f;

    constexpr float MAX_SNOW_HEIGHT = 30.0f;

    constexpr float CURSOR_SHAKE_RADIUS = 65.0f;

    constexpr float CURSOR_SHAKE_SPEED = 280.0f;

    constexpr float FALLING_SNOW_GRAVITY = 520.0f;

    constexpr int MAX_FALLING_SNOW = 700;

    constexpr int MIN_SURFACE_WIDTH = 100;

    constexpr int MIN_SURFACE_Y = 8;

    constexpr int SURFACE_SAMPLE_STEP = 8;
}


// =====================================================
// Constructor
// =====================================================

SnowSurfaceSystem::SnowSurfaceSystem()
{
}


// =====================================================
// Initialize
// =====================================================

void SnowSurfaceSystem::Initialize(
    int width,
    int height)
{
    width_ = width;
    height_ = height;

    surfaces_.clear();
    fallingSnow_.clear();

    surfaceDetectionTimer_ =
        0.0f;

    cursorShakeCooldown_ =
        0.0f;

    previousCursorX_ = -1;
    previousCursorY_ = -1;

    DetectSurfaces();
}


// =====================================================
// Surface validation
// =====================================================

bool SnowSurfaceSystem::IsValidSurface(
    int left,
    int right,
    int y) const
{
    if (right <= left)
        return false;

    if (
        right - left <
        MIN_SURFACE_WIDTH)
    {
        return false;
    }

    /*
        ���������� � ����� �������
        ������� ������ ���������.
    */
    if (y <= MIN_SURFACE_Y)
        return false;

    if (y >= height_)
        return false;

    return true;
}


// =====================================================
// Find surface
// =====================================================

SnowSurfaceSystem::Surface*
SnowSurfaceSystem::FindSurface(
    HWND hwnd)
{
    for (auto& surface : surfaces_)
    {
        if (surface.hwnd == hwnd)
        {
            return &surface;
        }
    }

    return nullptr;
}


// =====================================================
// Check whether window is really visible
// =====================================================

bool SnowSurfaceSystem::IsWindowSurfaceVisible(
    HWND hwnd,
    int left,
    int right,
    int y) const
{
    if (hwnd == nullptr)
        return true;

    if (!IsWindow(hwnd))
        return false;

    if (!IsWindowVisible(hwnd))
        return false;

    if (IsIconic(hwnd))
        return false;

    int totalSamples = 0;
    int visibleSamples = 0;

    for (
        int x = left;
        x < right;
        x += SURFACE_SAMPLE_STEP)
    {
        POINT point{};

        point.x = x;
        point.y = y + 2;

        if (point.y >= height_)
            point.y = height_ - 1;

        HWND hit =
            WindowFromPoint(point);

        if (hit == nullptr)
            continue;

        HWND root =
            GetAncestor(
                hit,
                GA_ROOT);

        ++totalSamples;

        if (root == hwnd)
        {
            ++visibleSamples;
        }
    }

    if (totalSamples == 0)
        return false;

    return
        visibleSamples * 3 >=
        totalSamples * 2;
}


// =====================================================
// Detect surfaces
// =====================================================

void SnowSurfaceSystem::DetectSurfaces()
{
    /*
        ��������� ������ �����������,
        ����� ���� �� ������� ���
        ������ ����������������.
    */
    std::vector<Surface> oldSurfaces =
        std::move(surfaces_);

    surfaces_.clear();

    // =================================================
    // Desktop surface
    // =================================================

    /*
        ������ ������.

        ������ desktop ������� ��� ������
        ������� ������:

            0 ---------------------- width
            |
            |
            |
            |
            +---------------------- height

        ��-�� ����� ������� ������ �����
        ������������ ���������:

        1. ������������ �������� �����;
        2. ������������ ������ �����.

        ��� ���� ����� ������������� ����
        �� ����� � ������ ��������.

        ������ desktop ����� ������ ���,
        ����� �� ������������ � taskbar.
    */

    HWND taskbar =
        FindWindowW(
            L"Shell_TrayWnd",
            nullptr);

    bool taskbarAtBottom = false;

    int taskbarTop = height_;

    int taskbarLeft = 0;
    int taskbarRight = width_;

    if (
        taskbar != nullptr &&
        IsWindowVisible(taskbar) &&
        !IsIconic(taskbar))
    {
        RECT taskbarRect{};

        if (
            GetWindowRect(
                taskbar,
                &taskbarRect))
        {
            const int left =
                static_cast<int>(
                    taskbarRect.left);

            const int right =
                static_cast<int>(
                    taskbarRect.right);

            const int top =
                static_cast<int>(
                    taskbarRect.top);

            const int bottom =
                static_cast<int>(
                    taskbarRect.bottom);

            /*
                ���������� ������ ������
                ������ �����.
            */
            if (
                bottom >= height_ - 5 &&
                top > height_ / 2)
            {
                taskbarAtBottom = true;

                taskbarTop = top;

                taskbarLeft =
                    std::max(
                        0,
                        left);

                taskbarRight =
                    std::min(
                        width_,
                        right);
            }
        }
    }

    // =================================================
    // Desktop surface � ������ �������
    // ���� taskbar.
    // =================================================

    if (taskbarAtBottom)
    {
        Surface desktop;

        desktop.hwnd = nullptr;

        desktop.left = 0;

        desktop.right = width_;

        /*
            ���� �� ������� ����� ������
            ������������� ���������������
            ����� ������� �����.
        */
        desktop.y =
            taskbarTop - 1;

        desktop.renderLeft = static_cast<float>(desktop.left);
        desktop.renderRight = static_cast<float>(desktop.right);
        desktop.renderY = static_cast<float>(desktop.y);

        desktop.visible = true;

        if (
            IsValidSurface(
                desktop.left,
                desktop.right,
                desktop.y))
        {
            desktop.snow.resize(
                static_cast<std::size_t>(
                    desktop.right -
                    desktop.left),
                0.0f);

            surfaces_.push_back(
                std::move(desktop));
        }
    }
    else
    {
        Surface desktop;

        desktop.hwnd = nullptr;

        desktop.left = 0;

        desktop.right = width_;

        desktop.y =
            height_ - 1;

        desktop.renderLeft = static_cast<float>(desktop.left);
        desktop.renderRight = static_cast<float>(desktop.right);
        desktop.renderY = static_cast<float>(desktop.y);

        desktop.visible = true;

        if (
            IsValidSurface(
                desktop.left,
                desktop.right,
                desktop.y))
        {
            desktop.snow.resize(
                static_cast<std::size_t>(
                    width_),
                0.0f);

            surfaces_.push_back(
                std::move(desktop));
        }
    }

    // =================================================
    // Windows
    // =================================================

    EnumWindows(
        [](HWND hwnd, LPARAM parameter)
        -> BOOL
        {
            auto* system =
                reinterpret_cast<
                SnowSurfaceSystem*
                >(parameter);

            if (!IsWindowVisible(hwnd))
                return TRUE;

            if (IsIconic(hwnd))
                return TRUE;

            wchar_t className[256]{};

            GetClassNameW(
                hwnd,
                className,
                256);

            /*
                �� ������������� ����
                ���������� ��� �����������.
            */
            if (
                wcscmp(
                    className,
                    L"ChristmasDesktopLayeredOverlay"
                ) == 0)
            {
                return TRUE;
            }

            if (
                wcscmp(
                    className,
                    L"ChristmasDesktopSettingsHost"
                ) == 0)
            {
                return TRUE;
            }

            if (
                wcscmp(
                    className,
                    L"ChristmasDesktopSettingsPanel"
                ) == 0)
            {
                return TRUE;
            }

            /*
                ������ ����� ��������������
                ��������.
            */
            if (
                wcscmp(
                    className,
                    L"Shell_TrayWnd"
                ) == 0)
            {
                return TRUE;
            }

            RECT rect{};

            if (!GetWindowRect(
                hwnd,
                &rect))
            {
                return TRUE;
            }

            int left =
                static_cast<int>(
                    rect.left);

            int right =
                static_cast<int>(
                    rect.right);

            int top =
                static_cast<int>(
                    rect.top);

            /*
                �� ��������� �����������
                ���� ������� ������� ������.
            */
            if (top <= MIN_SURFACE_Y)
            {
                return TRUE;
            }

            left =
                std::max(
                    0,
                    left);

            right =
                std::min(
                    system->width_,
                    right);

            top =
                std::max(
                    MIN_SURFACE_Y,
                    top);

            // Do not let the snow visually reach the outer frame.
            left += SURFACE_EDGE_MARGIN;
            right -= SURFACE_EDGE_MARGIN;

            if (
                !system->IsValidSurface(
                    left,
                    right,
                    top))
            {
                return TRUE;
            }

            /*
                �� ������ �����������,
                ���� ��� ����������
                ������� ������ �����.
            */
            if (
                !system->IsWindowSurfaceVisible(
                    hwnd,
                    left,
                    right,
                    top))
            {
                return TRUE;
            }

            SnowSurfaceSystem::Surface surface;

            surface.hwnd = hwnd;

            surface.left = left;

            surface.right = right;

            surface.y = top;

            surface.renderLeft = static_cast<float>(surface.left);
            surface.renderRight = static_cast<float>(surface.right);
            surface.renderY = static_cast<float>(surface.y);

            surface.visible = true;
            surface.stationaryTimer = 0.0f;

            surface.snow.resize(
                static_cast<std::size_t>(
                    right - left),
                0.0f);

            system->surfaces_.push_back(
                std::move(surface));

            return TRUE;
        },
        reinterpret_cast<LPARAM>(
            this));

    // =================================================
    // Taskbar
    // =================================================

    if (
        taskbarAtBottom &&
        taskbar != nullptr)
    {
        Surface surface;

        surface.hwnd =
            taskbar;

        surface.left =
            taskbarLeft;

        surface.right =
            taskbarRight;

        surface.y =
            taskbarTop;

        surface.renderLeft = static_cast<float>(surface.left);
        surface.renderRight = static_cast<float>(surface.right);
        surface.renderY = static_cast<float>(surface.y);

        surface.visible =
            true;

        surface.stationaryTimer = 0.0f;

        if (
            IsValidSurface(
                surface.left,
                surface.right,
                surface.y))
        {
            surface.snow.resize(
                static_cast<std::size_t>(
                    surface.right -
                    surface.left),
                0.0f);

            surfaces_.push_back(
                std::move(surface));
        }
    }

    // =================================================
    // Restore previous visual position
    // =================================================

    for (auto& newSurface :
        surfaces_)
    {
        for (const auto& oldSurface :
            oldSurfaces)
        {
            if (newSurface.hwnd != oldSurface.hwnd)
                continue;

            // Keep the old rendered position.
            // The target position is reached gradually in Update().
            newSurface.renderLeft =
                oldSurface.renderLeft;

            newSurface.renderRight =
                oldSurface.renderRight;

            newSurface.renderY =
                oldSurface.renderY;

            // If the window moved/resized, the one-second
            // settling timer starts over.
            const bool surfaceMoved =
                newSurface.left != oldSurface.left ||
                newSurface.right != oldSurface.right ||
                newSurface.y != oldSurface.y;

            if (surfaceMoved)
            {
                newSurface.stationaryTimer = 0.0f;

                // The old snow does not follow the window.
                Surface released =
                    oldSurface;

                ReleaseSurfaceSnow(
                    released);

                // The new position starts clean.
                std::fill(
                    newSurface.snow.begin(),
                    newSurface.snow.end(),
                    0.0f);

                break;
            }

            // Same position: preserve the snow and its
            // accumulated stationary time.
            newSurface.stationaryTimer =
                oldSurface.stationaryTimer;

            const int newWidth =
                static_cast<int>(
                    newSurface.snow.size());

            const int oldWidth =
                static_cast<int>(
                    oldSurface.snow.size());

            if (
                newWidth <= 0 ||
                oldWidth <= 0)
            {
                break;
            }

            for (int x = 0; x < newWidth; ++x)
            {
                int oldIndex = x;

                if (newWidth != oldWidth)
                {
                    const float t =
                        static_cast<float>(x) /
                        static_cast<float>(
                            std::max(
                                1,
                                newWidth - 1));

                    oldIndex =
                        static_cast<int>(
                            std::round(
                                t *
                                static_cast<float>(
                                    oldWidth - 1)));
                }

                oldIndex =
                    std::clamp(
                        oldIndex,
                        0,
                        oldWidth - 1);

                newSurface.snow[
                    static_cast<std::size_t>(x)] =
                    oldSurface.snow[
                        static_cast<std::size_t>(
                            oldIndex)];
            }

            break;
        }
    }

    // =================================================
    // Surfaces that disappeared
    // =================================================

    for (const auto& oldSurface :
        oldSurfaces)
    {
        if (oldSurface.hwnd == nullptr)
            continue;

        bool found = false;

        for (const auto& newSurface :
            surfaces_)
        {
            if (
                newSurface.hwnd ==
                oldSurface.hwnd)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            Surface released =
                oldSurface;

            ReleaseSurfaceSnow(
                released);
        }
    }
}


// =====================================================
// Add snow
// =====================================================

void SnowSurfaceSystem::AddSnow(
    Surface& surface,
    int localX,
    float amount)
{
    if (
        localX < 0 ||
        localX >=
        static_cast<int>(
            surface.snow.size()))
    {
        return;
    }

    float& value =
        surface.snow[
            static_cast<
                std::size_t
            >(localX)];

            value += amount;

            value =
                std::min(
                    value,
                    MAX_SNOW_HEIGHT);
}


// =====================================================
// Create falling snow
// =====================================================

void SnowSurfaceSystem::CreateFallingSnow(
    float x,
    float y,
    float amount,
    HWND sourceSurface)
{
    if (
        static_cast<int>(
            fallingSnow_.size()) >=
        MAX_FALLING_SNOW)
    {
        return;
    }

    randomSeed_ =
        randomSeed_ *
        1664525u +
        1013904223u;

    const float r1 =
        static_cast<float>(
            randomSeed_ &
            0x00FFFFFFu) /
        static_cast<float>(
            0x01000000u);

    randomSeed_ =
        randomSeed_ *
        1664525u +
        1013904223u;

    const float r2 =
        static_cast<float>(
            randomSeed_ &
            0x00FFFFFFu) /
        static_cast<float>(
            0x01000000u);

    FallingSnow snow;

    snow.x = x;

    snow.y = y;

    snow.velocityX =
        (r1 - 0.5f) *
        120.0f;

    snow.velocityY =
        30.0f +
        r2 * 90.0f;

    snow.size =
        1.0f +
        std::min(
            3.0f,
            amount / 8.0f);

    snow.sourceSurface = sourceSurface;

    // Give freshly shaken snow enough time to visibly
    // leave the roof before it can land on that same roof.
    snow.sourceIgnoreTimer =
        (sourceSurface != nullptr)
            ? 0.35f
            : 0.0f;

    snow.active = true;

    fallingSnow_.push_back(
        snow);
}


// =====================================================
// Release snow
// =====================================================

void SnowSurfaceSystem::ReleaseSurfaceSnow(
    Surface& surface)
{
    const int width =
        static_cast<int>(
            surface.snow.size());

    if (width <= 0)
        return;

    /*
        Do not simply emit one particle for every column:
        a wide window can exceed MAX_FALLING_SNOW and then
        only its left part would release snow.

        Instead, distribute the available particle budget
        uniformly over the entire width.
    */
    int activeColumns = 0;

    for (int x = 0; x < width; ++x)
    {
        if (
            surface.snow[
                static_cast<std::size_t>(x)] > 0.5f)
        {
            ++activeColumns;
        }
    }

    if (activeColumns <= 0)
    {
        std::fill(
            surface.snow.begin(),
            surface.snow.end(),
            0.0f);
        return;
    }

    const int particleBudget =
        std::max(
            1,
            MAX_FALLING_SNOW -
            static_cast<int>(
                fallingSnow_.size()));

    const int samples =
        std::min(
            activeColumns,
            particleBudget);

    const float step =
        static_cast<float>(
            activeColumns) /
        static_cast<float>(
            samples);

    float accumulator = 0.0f;

    for (int sample = 0;
         sample < samples;
         ++sample)
    {
        const int targetIndex =
            static_cast<int>(
                std::floor(
                    (static_cast<float>(sample) + 0.5f) *
                    step));

        int x = -1;
        int seen = 0;

        for (int candidate = 0;
             candidate < width;
             ++candidate)
        {
            if (
                surface.snow[
                    static_cast<std::size_t>(
                        candidate)] <= 0.5f)
            {
                continue;
            }

            if (seen == targetIndex)
            {
                x = candidate;
                break;
            }

            ++seen;
        }

        if (x < 0)
            continue;

        const float amount =
            surface.snow[
                static_cast<std::size_t>(x)];

        if (amount <= 0.5f)
            continue;

        // Several small pieces for thicker snow,
        // but never exceed the global particle budget.
        int pieces =
            std::max(
                1,
                static_cast<int>(
                    amount / 5.0f));

        pieces =
            std::min(
                pieces,
                3);

        for (int i = 0;
             i < pieces &&
             static_cast<int>(
                 fallingSnow_.size()) <
                 MAX_FALLING_SNOW;
             ++i)
        {
            CreateFallingSnow(
                surface.renderLeft +
                    static_cast<float>(x),
                surface.renderY -
                    amount,
                amount,
                surface.hwnd);
        }

        accumulator += amount;
    }

    std::fill(
        surface.snow.begin(),
        surface.snow.end(),
        0.0f);
}


// =====================================================
// Cursor snow shake
// =====================================================

void SnowSurfaceSystem::ShakeSnow(
    int cursorX,
    int cursorY,
    float cursorSpeed)
{
    if (
        cursorSpeed <
        CURSOR_SHAKE_SPEED)
    {
        return;
    }

    if (
        cursorShakeCooldown_ >
        0.0f)
    {
        return;
    }

    bool shaken = false;

    for (auto& surface :
        surfaces_)
    {
        if (!surface.visible)
            continue;

        if (
            cursorX <
            static_cast<int>(std::floor(surface.renderLeft)) -
            static_cast<int>(
                CURSOR_SHAKE_RADIUS))
        {
            continue;
        }

        if (
            cursorX >
            static_cast<int>(std::ceil(surface.renderRight)) +
            static_cast<int>(
                CURSOR_SHAKE_RADIUS))
        {
            continue;
        }

        const int localX =
            cursorX -
            static_cast<int>(std::floor(surface.renderLeft));

        int start =
            localX -
            static_cast<int>(
                CURSOR_SHAKE_RADIUS);

        int end =
            localX +
            static_cast<int>(
                CURSOR_SHAKE_RADIUS);

        start =
            std::max(
                0,
                start);

        end =
            std::min(
                static_cast<int>(
                    surface.snow.size()) -
                1,
                end);

        for (
            int x = start;
            x <= end;
            ++x)
        {
            float snowHeight =
                surface.snow[
                    static_cast<
                        std::size_t
                    >(x)];

                    if (snowHeight <= 0.5f)
                        continue;

                    // Top of the snow at this column.
                    const float snowTop =
                        surface.renderY -
                        snowHeight;

                    const float worldX =
                        surface.renderLeft +
                        static_cast<float>(x);

                    const float dx =
                        std::abs(
                            worldX -
                            static_cast<float>(
                                cursorX));

                    // The cursor only needs to be near the roof
                    // vertically. It no longer has to touch the
                    // exact top of each snow column.
                    const float distanceToRoof =
                        std::abs(
                            static_cast<float>(
                                cursorY) -
                            snowTop);

                    if (
                        dx >
                        CURSOR_SHAKE_RADIUS)
                    {
                        continue;
                    }

                    if (
                        distanceToRoof >
                        CURSOR_SHAKE_VERTICAL_TOLERANCE)
                    {
                        continue;
                    }

                    const float distance =
                        std::sqrt(
                            dx * dx +
                            distanceToRoof *
                            distanceToRoof);

                    const float influence =
                        std::max(
                            0.0f,
                            1.0f -
                            distance /
                            (
                                CURSOR_SHAKE_RADIUS +
                                CURSOR_SHAKE_VERTICAL_TOLERANCE
                            ));

                    const float removed =
                        snowHeight *
                        0.75f *
                        influence;

                    if (removed <= 0.05f)
                        continue;

                    surface.snow[
                        static_cast<
                            std::size_t
                        >(x)] -= removed;

                        if (
                            surface.snow[
                                static_cast<
                                    std::size_t
                                >(x)] < 0.0f)
                        {
                            surface.snow[
                                static_cast<
                                    std::size_t
                                >(x)] = 0.0f;
                        }

                        const int pieces =
                            std::max(
                                1,
                                static_cast<int>(
                                    removed * 1.5f));

                        for (
                            int i = 0;
                            i < pieces;
                            ++i)
                        {
                            CreateFallingSnow(
                                worldX,
                                snowTop,
                                removed,
                                surface.hwnd);
                        }

                        shaken = true;
        }
    }

    if (shaken)
    {
        cursorShakeCooldown_ =
            0.06f;
    }
}


// =====================================================
// Falling snow
// =====================================================

void SnowSurfaceSystem::UpdateFallingSnow(
    float deltaTime)
{
    for (auto& snow :
        fallingSnow_)
    {
        if (!snow.active)
            continue;

        if (snow.sourceIgnoreTimer > 0.0f)
        {
            snow.sourceIgnoreTimer -=
                deltaTime;

            if (snow.sourceIgnoreTimer < 0.0f)
            {
                snow.sourceIgnoreTimer = 0.0f;
            }
        }

        snow.velocityY +=
            FALLING_SNOW_GRAVITY *
            deltaTime;

        snow.x +=
            snow.velocityX *
            deltaTime;

        snow.y +=
            snow.velocityY *
            deltaTime;

        bool landed = false;

        for (auto& surface :
            surfaces_)
        {
            if (!surface.visible)
                continue;

            // Freshly shaken snow must leave its source roof
            // before it is allowed to land there again.
            if (
                snow.sourceIgnoreTimer > 0.0f &&
                surface.hwnd ==
                snow.sourceSurface)
            {
                continue;
            }

            // A recently moved window must not receive
            // falling snow either. It becomes a valid
            // landing surface only after the same 1-second
            // settling delay.
            if (
                surface.stationaryTimer <
                SURFACE_SETTLE_DELAY)
            {
                continue;
            }

            if (
                snow.x < surface.renderLeft ||
                snow.x >= surface.renderRight)
            {
                continue;
            }

            const int localX =
                static_cast<int>(
                    std::floor(
                        snow.x -
                        surface.renderLeft));

            if (
                localX < 0 ||
                localX >=
                static_cast<int>(
                    surface.snow.size()))
            {
                continue;
            }

            const float surfaceY =
                surface.renderY -
                surface.snow[
                    static_cast<
                        std::size_t
                    >(localX)];

                    if (
                        snow.y >=
                        surfaceY)
                    {
                        AddSnow(
                            surface,
                            localX,
                            0.35f);

                        landed = true;

                        break;
                    }
        }

        if (
            landed ||
            snow.y >
            static_cast<float>(
                height_ + 100))
        {
            snow.active = false;
        }
    }

    fallingSnow_.erase(
        std::remove_if(
            fallingSnow_.begin(),
            fallingSnow_.end(),
            [](const FallingSnow& snow)
            {
                return !snow.active;
            }),
        fallingSnow_.end());
}


// =====================================================
// Smooth snow
// =====================================================

void SnowSurfaceSystem::SmoothSurface(
    Surface& surface)
{
    if (
        surface.snow.size() <
        5)
    {
        return;
    }

    const std::vector<float> old =
        surface.snow;

    /*
        ��������� ����� ������
        �����������.

        ��� ������ ������������
        ����� ������ ������ �����.
    */
    for (
        std::size_t x = 1;
        x + 1 <
        surface.snow.size();
        ++x)
    {
        const float left =
            old[x - 1];

        const float center =
            old[x];

        const float right =
            old[x + 1];

        surface.snow[x] =
            center * 0.70f +
            left * 0.15f +
            right * 0.15f;
    }
}


// =====================================================
// Smooth surface position
// =====================================================

void SnowSurfaceSystem::SmoothSurfacePosition(
    Surface& surface,
    float deltaTime)
{
    if (deltaTime <= 0.0f)
        return;

    // Frame-rate independent exponential smoothing.
    const float factor =
        1.0f -
        std::exp(
            -SURFACE_POSITION_SMOOTHING *
            deltaTime);

    surface.renderLeft +=
        (static_cast<float>(surface.left) -
         surface.renderLeft) *
        factor;

    surface.renderRight +=
        (static_cast<float>(surface.right) -
         surface.renderRight) *
        factor;

    surface.renderY +=
        (static_cast<float>(surface.y) -
         surface.renderY) *
        factor;
}


// =====================================================
// Update
// =====================================================

void SnowSurfaceSystem::Update(
    float deltaTime,
    int cursorX,
    int cursorY,
    float cursorSpeed,
    int snowAmount,
    bool snowEnabled)
{
    surfaceDetectionTimer_ -=
        deltaTime;

    cursorShakeCooldown_ -=
        deltaTime;

    // -----------------------------------------------
    // ������������ ������������
    // -----------------------------------------------

    if (
        surfaceDetectionTimer_ <=
        0.0f)
    {
        DetectSurfaces();

        surfaceDetectionTimer_ =
            SURFACE_SCAN_INTERVAL;
    }

    // The window position can change between surface scans.
    // Smooth the visual position every frame so the snow does
    // not jump in 0.20-second steps.
    for (auto& surface : surfaces_)
    {
        if (!surface.visible)
            continue;

        SmoothSurfacePosition(
            surface,
            deltaTime);
    }

    // -----------------------------------------------
    // ����������
    // -----------------------------------------------

    for (auto& surface :
        surfaces_)
    {
        if (!surface.visible)
            continue;

        // The timer advances only while the detected window
        // geometry stays unchanged. During movement it is reset
        // by DetectSurfaces().
        surface.stationaryTimer =
            std::min(
                SURFACE_SETTLE_DELAY,
                surface.stationaryTimer +
                    deltaTime);

        // A moving/recently moved window cannot receive
        // new accumulated snow.
        if (
            surface.stationaryTimer <
            SURFACE_SETTLE_DELAY)
        {
            continue;
        }

        // Частота снегопада напрямую определяет
        // скорость накопления сугроба.
        //
        // 250 = нормальная скорость.
        // 500 = примерно вдвое быстрее.
        // 0 = накопления нет.
        const float snowIntensity =
            snowEnabled
                ? std::clamp(
                    static_cast<float>(
                        snowAmount
                    ) / 250.0f,
                    0.0f,
                    2.0f
                )
                : 0.0f;

        if (snowIntensity <= 0.0f)
        {
            continue;
        }

        for (
            std::size_t x = 0;
            x < surface.snow.size();
            ++x)
        {
            randomSeed_ =
                randomSeed_ *
                1664525u +
                1013904223u;

            const float random =
                static_cast<float>(
                    randomSeed_ &
                    0xFFu) /
                255.0f;

            const float rate =
                SNOW_ACCUMULATION_SPEED *
                snowIntensity *
                (
                    0.70f +
                    random * 0.60f
                );

            surface.snow[x] +=
                rate *
                deltaTime;

            surface.snow[x] =
                std::min(
                    surface.snow[x],
                    MAX_SNOW_HEIGHT);
        }

        SmoothSurface(
            surface);
    }

    // -----------------------------------------------
    // ����������� ��������� ����
    // -----------------------------------------------

    ShakeSnow(
        cursorX,
        cursorY,
        cursorSpeed);

    // -----------------------------------------------
    // ������� ����������� �����
    // -----------------------------------------------

    UpdateFallingSnow(
        deltaTime);
}


// =====================================================
// Pixel blending
// =====================================================

void SnowSurfaceSystem::DrawSnowPixel(
    std::uint8_t* pixels,
    int x,
    int y,
    std::uint8_t alpha)
{
    if (pixels == nullptr)
        return;

    if (
        x < 0 ||
        x >= width_ ||
        y < 0 ||
        y >= height_)
    {
        return;
    }

    const std::size_t index =
        (
            static_cast<
            std::size_t
            >(y) *
            static_cast<
            std::size_t
            >(width_) +
            static_cast<
            std::size_t
            >(x)
            ) * 4;

    const float src =
        static_cast<float>(
            alpha) /
        255.0f;

    const float dst =
        static_cast<float>(
            pixels[index + 3]) /
        255.0f;

    const float result =
        src +
        dst *
        (1.0f - src);

    pixels[index + 0] = 255;
    pixels[index + 1] = 255;
    pixels[index + 2] = 255;

    pixels[index + 3] =
        static_cast<
        std::uint8_t
        >(
            std::min(
                1.0f,
                result) *
            255.0f);
}


// =====================================================
// Snow cap
// =====================================================

void SnowSurfaceSystem::DrawSnowCap(
    std::uint8_t* pixels,
    const Surface& surface)
{
    const int width =
        static_cast<int>(
            surface.snow.size());

    if (width <= 0)
        return;

    const int edgeFade =
        std::min(
            SURFACE_EDGE_FADE,
            width / 2);

    // Never draw directly on the first/last few pixels of a window.
    // The soft fade makes the snow look naturally attached instead
    // of creating a white strip sticking out from the frame.
    for (
        int x = 0;
        x < width;
        ++x)
    {
        const float height =
            surface.snow[
                static_cast<std::size_t>(x)];

        if (height <= 0.1f)
            continue;

        const int x0 =
            std::max(0, x - 6);

        const int x1 =
            std::min(width - 1, x + 6);

        float average = 0.0f;
        int count = 0;

        for (int i = x0; i <= x1; ++i)
        {
            average +=
                surface.snow[
                    static_cast<std::size_t>(i)];
            ++count;
        }

        if (count > 0)
        {
            average /=
                static_cast<float>(count);
        }

        const float top =
            surface.renderY - height;

        const int visibleHeight =
            static_cast<int>(
                std::ceil(height));

        for (
            int dy = 0;
            dy < visibleHeight;
            ++dy)
        {
            const float normalized =
                static_cast<float>(dy) /
                std::max(1.0f, height);

            float alpha =
                18.0f +
                220.0f *
                std::pow(
                    normalized,
                    0.58f);

            const float localDifference =
                std::abs(height - average);

            if (localDifference > 4.0f)
            {
                alpha *= 0.86f;
            }

            if (normalized < 0.12f)
            {
                alpha *=
                    normalized / 0.12f;
            }

            float edgeAlpha = 1.0f;

            if (x < edgeFade)
            {
                edgeAlpha =
                    static_cast<float>(x) /
                    static_cast<float>(edgeFade);
            }
            else if (x >= width - edgeFade)
            {
                edgeAlpha =
                    static_cast<float>(width - 1 - x) /
                    static_cast<float>(edgeFade);
            }

            edgeAlpha =
                std::clamp(edgeAlpha, 0.0f, 1.0f);

            alpha *= edgeAlpha;

            if (alpha > 225.0f)
                alpha = 225.0f;

            if (alpha < 1.0f)
                continue;

            const int py =
                static_cast<int>(
                    std::floor(
                        top +
                        static_cast<float>(dy)));

            const int px =
                static_cast<int>(
                    std::floor(
                        surface.renderLeft +
                        static_cast<float>(x)));

            DrawSnowPixel(
                pixels,
                px,
                py,
                static_cast<std::uint8_t>(alpha));
        }

        const float clampedEdgeAlpha =
            (x < edgeFade)
                ? std::clamp(
                    static_cast<float>(x) /
                    static_cast<float>(edgeFade),
                    0.0f,
                    1.0f)
                : (x >= width - edgeFade)
                    ? std::clamp(
                        static_cast<float>(width - 1 - x) /
                        static_cast<float>(edgeFade),
                        0.0f,
                        1.0f)
                    : 1.0f;

        const int edgeY =
            static_cast<int>(
                std::floor(top));

        const int edgeX =
            static_cast<int>(
                std::floor(
                    surface.renderLeft +
                    static_cast<float>(x)));

        const std::uint8_t crestAlpha =
            static_cast<std::uint8_t>(
                24.0f * clampedEdgeAlpha);

        if (crestAlpha > 0)
        {
            DrawSnowPixel(
                pixels,
                edgeX,
                edgeY,
                crestAlpha);
        }

        if (edgeY > 0)
        {
            const std::uint8_t upperAlpha =
                static_cast<std::uint8_t>(
                    8.0f * clampedEdgeAlpha);

            if (upperAlpha > 0)
            {
                DrawSnowPixel(
                    pixels,
                    edgeX,
                    edgeY - 1,
                    upperAlpha);
            }
        }
    }
}


// =====================================================
// Render
// =====================================================

void SnowSurfaceSystem::Render(
    std::uint8_t* pixels)
{
    if (pixels == nullptr)
        return;

    // -----------------------------------------------
    // �������
    // -----------------------------------------------

    for (const auto& surface :
        surfaces_)
    {
        if (!surface.visible)
            continue;

        DrawSnowCap(
            pixels,
            surface);
    }

    // -----------------------------------------------
    // �������� ����� ����������� ����
    // -----------------------------------------------

    for (const auto& snow :
        fallingSnow_)
    {
        if (!snow.active)
            continue;

        const int cx =
            static_cast<int>(
                snow.x);

        const int cy =
            static_cast<int>(
                snow.y);

        const int radius =
            std::max(
                1,
                static_cast<int>(
                    snow.size));

        for (
            int dy = -radius;
            dy <= radius;
            ++dy)
        {
            for (
                int dx = -radius;
                dx <= radius;
                ++dx)
            {
                if (
                    dx * dx +
                    dy * dy >
                    radius * radius)
                {
                    continue;
                }

                DrawSnowPixel(
                    pixels,
                    cx + dx,
                    cy + dy,
                    210);
            }
        }
    }
}