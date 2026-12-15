#pragma once

#include <cstdint>
#include <vector>

class SnowSystem
{
public:
    SnowSystem();

    void Initialize(
        int width,
        int height,
        int particleCount
    );

    void SetParticleCount(
        int particleCount
    );

    void SetWind(
        int directionDegrees,
        int speedPercent
    );

    void Update(float deltaTime);

    void Render(
        std::uint8_t* pixels
    );

private:
    struct SnowParticle
    {
        float x = 0.0f;
        float y = 0.0f;

        float speed = 0.0f;
        float size = 0.0f;

        float drift = 0.0f;
        float phase = 0.0f;
    };

    void ResetParticle(
        SnowParticle& particle,
        bool randomY
    );

    int width_ = 0;
    int height_ = 0;

    std::vector<SnowParticle> particles_;

    unsigned int randomSeed_ = 123456789u;

    float windDirectionRadians_ = 0.0f;
    float windSpeedPixelsPerSecond_ = 0.0f;
};