#include "SnowGroundSystem.h"

#include <cmath>

SnowGroundSystem::SnowGroundSystem()
{
}

void SnowGroundSystem::Initialize(
    int width,
    int height)
{
    width_ = width;
    height_ = height;

    if (width_ <= 0)
        return;

    snowHeight_.resize(
        width_
    );

    for (int x = 0;
        x < width_;
        ++x)
    {
        const float wave =
            std::sin(
                static_cast<float>(x) *
                0.008f
            );

        const float wave2 =
            std::sin(
                static_cast<float>(x) *
                0.021f
            );

        snowHeight_[x] =
            8.0f +
            wave * 3.0f +
            wave2 * 2.0f;
    }
}

void SnowGroundSystem::Update(
    float deltaTime)
{
    animationTime_ +=
        deltaTime;

    // Пока слой статический.
    // В дальнейшем сюда добавим
    // постепенное накопление снега.
}

void SnowGroundSystem::Render(
    std::uint8_t* pixels)
{
    if (pixels == nullptr)
        return;

    for (int x = 0;
        x < width_;
        ++x)
    {
        const int snowHeight =
            static_cast<int>(
                snowHeight_[x]
                );

        for (int y = 0;
            y < snowHeight;
            ++y)
        {
            const int screenY =
                height_ - 1 - y;

            const float distance =
                static_cast<float>(
                    y
                    ) /
                static_cast<float>(
                    snowHeight
                    );

            const std::uint8_t alpha =
                static_cast<std::uint8_t>(
                    180.0f -
                    distance * 70.0f
                    );

            const std::size_t index =
                (
                    static_cast<std::size_t>(
                        screenY
                        ) *
                    static_cast<std::size_t>(
                        width_
                        ) +
                    static_cast<std::size_t>(
                        x
                        )
                    ) * 4;

            pixels[index + 0] = 245;
            pixels[index + 1] = 248;
            pixels[index + 2] = 255;
            pixels[index + 3] = alpha;
        }
    }
}