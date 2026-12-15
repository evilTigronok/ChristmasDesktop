#include "SnowSystem.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float TWO_PI = 6.28318530718f;
    constexpr float PI = 3.14159265359f;
}

SnowSystem::SnowSystem()
{
}

void SnowSystem::Initialize(
    int width,
    int height,
    int particleCount)
{
    width_ = width;
    height_ = height;

    particles_.clear();
    particles_.resize(
        particleCount
    );

    for (auto& particle : particles_)
    {
        ResetParticle(
            particle,
            true
        );
    }
}
void SnowSystem::SetParticleCount(
    int particleCount)
{
    if (particleCount < 0)
        particleCount = 0;

    if (particleCount ==
        static_cast<int>(particles_.size()))
    {
        return;
    }

    particles_.resize(
        particleCount
    );

    for (auto& particle : particles_)
    {
        if (particle.speed <= 0.0f)
        {
            ResetParticle(
                particle,
                true
            );
        }
    }
}
void SnowSystem::SetWind(int directionDegrees, int speedPercent)
{
    directionDegrees = std::clamp(directionDegrees, -90, 90);
    speedPercent = std::clamp(speedPercent, 0, 100);

    windDirectionRadians_ =
        static_cast<float>(directionDegrees) * PI / 180.0f;

    windSpeedPixelsPerSecond_ =
        static_cast<float>(speedPercent) * 2.6f;
}

void SnowSystem::ResetParticle(
    SnowParticle& particle,
    bool randomY)
{
    /*
        ������� ������� ���������
        ��������������� �����.

        ��� �� ����� std::random_device:
        ������� ������ ���� �����������
        �����.
    */
    randomSeed_ =
        randomSeed_ * 1664525u +
        1013904223u;

    const float random01 =
        static_cast<float>(
            randomSeed_ & 0x00FFFFFFu
            ) /
        static_cast<float>(
            0x01000000u
            );

    randomSeed_ =
        randomSeed_ * 1664525u +
        1013904223u;

    const float random02 =
        static_cast<float>(
            randomSeed_ & 0x00FFFFFFu
            ) /
        static_cast<float>(
            0x01000000u
            );

    randomSeed_ =
        randomSeed_ * 1664525u +
        1013904223u;

    const float random03 =
        static_cast<float>(
            randomSeed_ & 0x00FFFFFFu
            ) /
        static_cast<float>(
            0x01000000u
            );

    particle.x =
        random01 *
        static_cast<float>(width_);

    if (randomY)
    {
        particle.y =
            random02 *
            static_cast<float>(height_);
    }
    else
    {
        particle.y = -10.0f;
    }

    /*
        �������� �������.
    */
    particle.speed =
        35.0f +
        random02 * 65.0f;

    /*
        ������ ��������.
    */
    particle.size =
        1.0f +
        random03 * 3.0f;

    /*
        �������������� ��������.
    */
    particle.drift =
        8.0f +
        random01 * 20.0f;

    particle.phase =
        random03 * TWO_PI;
}

void SnowSystem::Update(
    float deltaTime)
{
    for (auto& particle : particles_)
    {
        particle.y +=
            particle.speed *
            deltaTime;

        particle.phase +=
            deltaTime * 1.5f;

        /*
            Порывы ветра.
        */
        const float gust =
            0.85f +
            0.15f * std::sin(particle.phase * 0.45f);

        const float windVelocity =
            std::sin(windDirectionRadians_) *
            windSpeedPixelsPerSecond_ *
            gust;

        particle.x +=
            (std::sin(particle.phase) * particle.drift +
            windVelocity) *
            deltaTime;

        /*
            ���� �������� ����
            �� ������ ������� �
            ���������� � ������.
        */
        if (
            particle.y >
            static_cast<float>(height_) + 10.0f)
        {
            ResetParticle(
                particle,
                false
            );
        }

        /*
            ���� ���� ������
            �� ����� ����.
        */
        if (particle.x < -10.0f)
        {
            particle.x =
                static_cast<float>(width_) +
                10.0f;
        }

        /*
            ���� ���� �� ������ ����.
        */
        if (
            particle.x >
            static_cast<float>(width_) + 10.0f)
        {
            particle.x = -10.0f;
        }
    }
}

void SnowSystem::Render(
    std::uint8_t* pixels)
{
    if (pixels == nullptr)
        return;

    for (const auto& particle : particles_)
    {
        const int centerX =
            static_cast<int>(
                particle.x
                );

        const int centerY =
            static_cast<int>(
                particle.y
                );

        const int radius =
            static_cast<int>(
                particle.size
                );

        for (int dy = -radius;
            dy <= radius;
            ++dy)
        {
            for (int dx = -radius;
                dx <= radius;
                ++dx)
            {
                /*
                    ������� ��������.
                */
                if (
                    dx * dx +
                    dy * dy >
                    radius * radius)
                {
                    continue;
                }

                const int px =
                    centerX + dx;

                const int py =
                    centerY + dy;

                if (
                    px < 0 ||
                    px >= width_ ||
                    py < 0 ||
                    py >= height_)
                {
                    continue;
                }

                const std::size_t index =
                    (
                        static_cast<std::size_t>(py) *
                        static_cast<std::size_t>(width_) +
                        static_cast<std::size_t>(px)
                        ) * 4;

                /*
                    BGRA.

                    ��������� �����
                    ������������ ��������.
                */
                pixels[index + 0] = 255;
                pixels[index + 1] = 255;
                pixels[index + 2] = 255;
                pixels[index + 3] = 255;
            }
        }
    }
}