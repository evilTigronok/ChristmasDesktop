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
    // Static ground snow is disabled on Linux.
    // All snow accumulation is handled by SnowSurfaceSystem.
}