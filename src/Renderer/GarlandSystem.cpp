#include "GarlandSystem.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
    constexpr float PI = 3.14159265358979323846f;

    float Distance(
        float x0,
        float y0,
        float x1,
        float y1)
    {
        const float dx = x1 - x0;
        const float dy = y1 - y0;

        return std::sqrt(
            dx * dx + dy * dy
        );
    }

    float Clamp01(float value)
    {
        return std::clamp(
            value,
            0.0f,
            1.0f
        );
    }
}

GarlandSystem::GarlandSystem()
{
}

void GarlandSystem::Initialize(
    int width,
    int height)
{
    width_ = width;
    height_ = height;

    time_ = 0.0f;

    // Начинаем с небольшой красивой
    // готовой верхней траектории.
    if (path_.empty())
    {
        path_.push_back(
            Point{
                30.0f,
                45.0f
            }
        );

        path_.push_back(
            Point{
                static_cast<float>(width_) - 30.0f,
                45.0f
            }
        );
    }

    RebuildBulbs();
}

void GarlandSystem::BeginPlacement()
{
    placementActive_ = true;
    drawing_ = false;
    waitingForRelease_ = true;

    path_.clear();
    bulbs_.clear();

    lastCursorX_ = -1;
    lastCursorY_ = -1;
}

bool GarlandSystem::IsPlacementActive() const
{
    return placementActive_;
}

bool GarlandSystem::HasPath() const
{
    return path_.size() >= 2;
}

void GarlandSystem::UpdatePlacement(
    int cursorX,
    int cursorY,
    bool leftButtonDown)
{
    if (!placementActive_)
        return;

    // Кнопка "Развесить гирлянду" сама нажата
    // в момент запуска режима. Игнорируем это
    // нажатие и ждём полного отпускания ЛКМ.
    if (waitingForRelease_)
    {
        if (!leftButtonDown)
        {
            waitingForRelease_ = false;
        }

        return;
    }

    if (!leftButtonDown)
    {
        if (drawing_)
        {
            drawing_ = false;
            placementActive_ = false;
            waitingForRelease_ = false;

            RebuildBulbs();
        }

        return;
    }

    if (cursorX < 0 ||
        cursorY < 0 ||
        cursorX >= width_ ||
        cursorY >= height_)
    {
        return;
    }

    if (!drawing_)
    {
        drawing_ = true;

        path_.push_back(
            Point{
                static_cast<float>(cursorX),
                static_cast<float>(cursorY)
            }
        );

        lastCursorX_ = cursorX;
        lastCursorY_ = cursorY;

        return;
    }

    const float distance =
        Distance(
            static_cast<float>(lastCursorX_),
            static_cast<float>(lastCursorY_),
            static_cast<float>(cursorX),
            static_cast<float>(cursorY)
        );

    if (distance >= MIN_POINT_DISTANCE)
    {
        path_.push_back(
            Point{
                static_cast<float>(cursorX),
                static_cast<float>(cursorY)
            }
        );

        lastCursorX_ = cursorX;
        lastCursorY_ = cursorY;
    }
}

void GarlandSystem::ClearPath()
{
    path_.clear();
    bulbs_.clear();
}

std::vector<std::uint8_t> GarlandSystem::SerializePath() const
{
    const std::uint32_t count =
        static_cast<std::uint32_t>(path_.size());

    std::vector<std::uint8_t> data;
    data.resize(
        sizeof(std::uint32_t) +
        static_cast<std::size_t>(count) *
            sizeof(float) * 2u
    );

    std::memcpy(
        data.data(),
        &count,
        sizeof(count)
    );

    std::size_t offset = sizeof(count);

    for (const Point& point : path_)
    {
        std::memcpy(
            data.data() + offset,
            &point.x,
            sizeof(point.x)
        );
        offset += sizeof(point.x);

        std::memcpy(
            data.data() + offset,
            &point.y,
            sizeof(point.y)
        );
        offset += sizeof(point.y);
    }

    return data;
}

void GarlandSystem::DeserializePath(
    const std::vector<std::uint8_t>& data)
{
    path_.clear();
    bulbs_.clear();

    if (data.size() < sizeof(std::uint32_t))
        return;

    std::uint32_t count = 0;

    std::memcpy(
        &count,
        data.data(),
        sizeof(count)
    );

    constexpr std::uint32_t MAX_POINTS = 100000u;

    if (count > MAX_POINTS)
        return;

    const std::size_t requiredSize =
        sizeof(std::uint32_t) +
        static_cast<std::size_t>(count) *
            sizeof(float) * 2u;

    if (data.size() != requiredSize)
        return;

    path_.reserve(count);

    std::size_t offset = sizeof(std::uint32_t);

    for (std::uint32_t i = 0; i < count; ++i)
    {
        Point point{};

        std::memcpy(
            &point.x,
            data.data() + offset,
            sizeof(point.x)
        );
        offset += sizeof(point.x);

        std::memcpy(
            &point.y,
            data.data() + offset,
            sizeof(point.y)
        );
        offset += sizeof(point.y);

        if (
            point.x >= 0.0f &&
            point.y >= 0.0f &&
            point.x < static_cast<float>(width_) &&
            point.y < static_cast<float>(height_)
        )
        {
            path_.push_back(point);
        }
    }

    RebuildBulbs();
}

void GarlandSystem::Update(
    float deltaTime)
{
    time_ += deltaTime;

    if (time_ > 100000.0f)
        time_ = 0.0f;
}

void GarlandSystem::RebuildBulbs()
{
    bulbs_.clear();

    if (path_.size() < 2)
        return;

    float totalLength = 0.0f;

    for (std::size_t i = 1;
         i < path_.size();
         ++i)
    {
        totalLength +=
            Distance(
                path_[i - 1].x,
                path_[i - 1].y,
                path_[i].x,
                path_[i].y
            );
    }

    if (totalLength < 1.0f)
        return;

    const int bulbCount =
        std::max(
            2,
            static_cast<int>(
                totalLength /
                BULB_SPACING
            ) + 1
        );

    bulbs_.reserve(
        static_cast<std::size_t>(
            bulbCount
        )
    );

    float targetDistance = 0.0f;
    float segmentStart = 0.0f;

    std::size_t segmentIndex = 1;

    for (int i = 0;
         i < bulbCount;
         ++i)
    {
        targetDistance =
            (totalLength *
             static_cast<float>(i)) /
            static_cast<float>(
                bulbCount - 1
            );

        while (
            segmentIndex < path_.size() &&
            segmentStart +
                Distance(
                    path_[segmentIndex - 1].x,
                    path_[segmentIndex - 1].y,
                    path_[segmentIndex].x,
                    path_[segmentIndex].y
                ) <
                targetDistance)
        {
            segmentStart +=
                Distance(
                    path_[segmentIndex - 1].x,
                    path_[segmentIndex - 1].y,
                    path_[segmentIndex].x,
                    path_[segmentIndex].y
                );

            ++segmentIndex;
        }

        if (segmentIndex >= path_.size())
            segmentIndex =
                path_.size() - 1;

        const float segmentLength =
            Distance(
                path_[segmentIndex - 1].x,
                path_[segmentIndex - 1].y,
                path_[segmentIndex].x,
                path_[segmentIndex].y
            );

        const float localDistance =
            targetDistance -
            segmentStart;

        const float t =
            (segmentLength > 0.001f)
                ? Clamp01(
                    localDistance /
                    segmentLength
                )
                : 0.0f;

        const Point& a =
            path_[segmentIndex - 1];

        const Point& b =
            path_[segmentIndex];

        Bulb bulb{};

        bulb.position.x =
            a.x +
            (b.x - a.x) * t;

        bulb.position.y =
            a.y +
            (b.y - a.y) * t;

        bulb.phase =
            static_cast<float>(i) *
            0.73f;

        bulb.colorIndex =
            i % 4;

        // Часть лампочек изначально выключена.
        bulb.initiallyLit =
            (i % 5) != 0;

        bulbs_.push_back(
            bulb
        );
    }
}

float GarlandSystem::GetBulbBrightness(
    const Bulb& bulb,
    float time,
    int mode) const
{
    if (mode == 0)
        return 0.0f;

    if (mode == 1)
    {
        return bulb.initiallyLit
            ? 1.0f
            : 0.12f;
    }

    if (mode == 2)
    {
        const float wave =
            0.5f +
            0.5f *
            std::sin(
                time * 1.5f +
                bulb.phase
            );

        return bulb.initiallyLit
            ? 0.35f +
              wave * 0.65f
            : 0.08f;
    }

    if (mode == 3)
    {
        const float wave =
            std::sin(
                time * 4.0f +
                bulb.phase
            );

        return wave > 0.0f
            ? 1.0f
            : 0.10f;
    }

    if (mode == 4)
    {
        const float wave =
            0.5f +
            0.5f *
            std::sin(
                time * 3.0f -
                bulb.phase
            );

        return 0.18f +
            wave * 0.82f;
    }

    if (mode == 5)
    {
        return 0.75f +
            0.25f *
            std::sin(
                time * 0.9f +
                bulb.phase
            );
    }

    // Mode 6: мягкое случайное
    // псевдомерцание.
    const float wave =
        std::sin(
            time * 5.0f +
            bulb.phase * 3.7f
        );

    return wave > 0.35f
        ? 1.0f
        : 0.10f;
}

void GarlandSystem::GetPaletteColor(
    int palette,
    int colorIndex,
    std::uint8_t& r,
    std::uint8_t& g,
    std::uint8_t& b) const
{
    colorIndex %= 4;

    if (palette == 0)
    {
        // Классическая
        constexpr std::uint8_t colors[4][3] =
        {
            { 255, 45, 45 },
            { 45, 220, 85 },
            { 255, 210, 60 },
            { 70, 150, 255 }
        };

        r = colors[colorIndex][0];
        g = colors[colorIndex][1];
        b = colors[colorIndex][2];
        return;
    }

    if (palette == 1)
    {
        // Тёплая
        constexpr std::uint8_t colors[4][3] =
        {
            { 255, 235, 180 },
            { 255, 205, 105 },
            { 255, 170, 75 },
            { 255, 245, 215 }
        };

        r = colors[colorIndex][0];
        g = colors[colorIndex][1];
        b = colors[colorIndex][2];
        return;
    }

    if (palette == 2)
    {
        // Ледяная
        constexpr std::uint8_t colors[4][3] =
        {
            { 170, 230, 255 },
            { 90, 190, 255 },
            { 215, 245, 255 },
            { 120, 150, 255 }
        };

        r = colors[colorIndex][0];
        g = colors[colorIndex][1];
        b = colors[colorIndex][2];
        return;
    }

    if (palette == 3)
    {
        // Конфетная
        constexpr std::uint8_t colors[4][3] =
        {
            { 255, 75, 115 },
            { 90, 220, 255 },
            { 255, 220, 70 },
            { 170, 95, 255 }
        };

        r = colors[colorIndex][0];
        g = colors[colorIndex][1];
        b = colors[colorIndex][2];
        return;
    }

    if (palette == 4)
    {
        // Радуга
        constexpr std::uint8_t colors[4][3] =
        {
            { 255, 60, 60 },
            { 255, 220, 60 },
            { 70, 255, 120 },
            { 80, 150, 255 }
        };

        r = colors[colorIndex][0];
        g = colors[colorIndex][1];
        b = colors[colorIndex][2];
        return;
    }

    // Красно-белая
    constexpr std::uint8_t colors[4][3] =
    {
        { 255, 50, 50 },
        { 255, 245, 235 },
        { 255, 70, 70 },
        { 255, 255, 255 }
    };

    r = colors[colorIndex][0];
    g = colors[colorIndex][1];
    b = colors[colorIndex][2];
}

void GarlandSystem::DrawPixel(
    std::uint8_t* pixels,
    int width,
    int height,
    int x,
    int y,
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b,
    std::uint8_t a) const
{
    if (
        x < 0 ||
        y < 0 ||
        x >= width ||
        y >= height)
    {
        return;
    }

    const std::size_t index =
        (
            static_cast<std::size_t>(y) *
            static_cast<std::size_t>(width) +
            static_cast<std::size_t>(x)
        ) * 4u;

    pixels[index + 0] = b;
    pixels[index + 1] = g;
    pixels[index + 2] = r;
    pixels[index + 3] = a;
}

void GarlandSystem::DrawCircle(
    std::uint8_t* pixels,
    int width,
    int height,
    int cx,
    int cy,
    int radius,
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b,
    std::uint8_t a) const
{
    for (int dy = -radius;
         dy <= radius;
         ++dy)
    {
        for (int dx = -radius;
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

            DrawPixel(
                pixels,
                width,
                height,
                cx + dx,
                cy + dy,
                r,
                g,
                b,
                a
            );
        }
    }
}

void GarlandSystem::DrawLine(
    std::uint8_t* pixels,
    int width,
    int height,
    int x0,
    int y0,
    int x1,
    int y1,
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b,
    std::uint8_t a) const
{
    const int dx =
        std::abs(x1 - x0);

    const int dy =
        std::abs(y1 - y0);

    const int sx =
        (x0 < x1)
            ? 1
            : -1;

    const int sy =
        (y0 < y1)
            ? 1
            : -1;

    int err =
        dx - dy;

    while (true)
    {
        DrawPixel(
            pixels,
            width,
            height,
            x0,
            y0,
            r,
            g,
            b,
            a
        );

        if (x0 == x1 &&
            y0 == y1)
        {
            break;
        }

        const int e2 =
            2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

void GarlandSystem::Render(
    std::uint8_t* pixels,
    int width,
    int height,
    int mode,
    int palette,
    float opacity) const
{
    if (
        pixels == nullptr ||
        path_.size() < 2)
    {
        return;
    }

    const float clampedOpacity =
        Clamp01(opacity);

    // Провод.
    for (std::size_t i = 1;
         i < path_.size();
         ++i)
    {
        DrawLine(
            pixels,
            width,
            height,
            static_cast<int>(
                path_[i - 1].x
            ),
            static_cast<int>(
                path_[i - 1].y
            ),
            static_cast<int>(
                path_[i].x
            ),
            static_cast<int>(
                path_[i].y
            ),
            42,
            42,
            42,
            static_cast<std::uint8_t>(
                220.0f *
                clampedOpacity
            )
        );
    }

    if (mode == 0)
        return;

    for (const Bulb& bulb : bulbs_)
    {
        const float brightness =
            Clamp01(
                GetBulbBrightness(
                    bulb,
                    time_,
                    mode
                )
            );

        std::uint8_t r = 0;
        std::uint8_t g = 0;
        std::uint8_t b = 0;

        GetPaletteColor(
            palette,
            bulb.colorIndex,
            r,
            g,
            b
        );

        const int cx =
            static_cast<int>(
                bulb.position.x
            );

        const int cy =
            static_cast<int>(
                bulb.position.y
            );

        // Мягкий ореол.
        if (brightness > 0.35f)
        {
            const std::uint8_t glowAlpha =
                static_cast<std::uint8_t>(
                    35.0f *
                    brightness *
                    clampedOpacity
                );

            DrawCircle(
                pixels,
                width,
                height,
                cx,
                cy,
                4,
                r,
                g,
                b,
                glowAlpha
            );
        }

        if (brightness < 0.2f)
        {
            // Потухшая лампочка.
            DrawCircle(
                pixels,
                width,
                height,
                cx,
                cy,
                2,
                55,
                55,
                55,
                static_cast<std::uint8_t>(
                    230.0f *
                    clampedOpacity
                )
            );

            DrawPixel(
                pixels,
                width,
                height,
                cx,
                cy - 1,
                90,
                90,
                90,
                static_cast<std::uint8_t>(
                    180.0f *
                    clampedOpacity
                )
            );

            continue;
        }

        const std::uint8_t alpha =
            static_cast<std::uint8_t>(
                255.0f *
                clampedOpacity
            );

        // Маленькая лампочка.
        DrawCircle(
            pixels,
            width,
            height,
            cx,
            cy,
            2,
            r,
            g,
            b,
            alpha
        );

        // Белый блик.
        if (brightness > 0.7f)
        {
            DrawPixel(
                pixels,
                width,
                height,
                cx - 1,
                cy - 1,
                255,
                255,
                255,
                static_cast<std::uint8_t>(
                    220.0f *
                    clampedOpacity
                )
            );
        }
    }

    // В режиме установки показываем
    // траекторию, которую пользователь рисует.
    if (placementActive_)
    {
        for (std::size_t i = 1;
             i < path_.size();
             ++i)
        {
            DrawLine(
                pixels,
                width,
                height,
                static_cast<int>(
                    path_[i - 1].x
                ),
                static_cast<int>(
                    path_[i - 1].y
                ),
                static_cast<int>(
                    path_[i].x
                ),
                static_cast<int>(
                    path_[i].y
                ),
                255,
                255,
                255,
                220
            );
        }
    }
}
