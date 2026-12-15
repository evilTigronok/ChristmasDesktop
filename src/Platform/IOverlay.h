
#pragma once

class IOverlay
{
public:
    virtual ~IOverlay() = default;

    virtual bool Create() = 0;

    virtual void Show() = 0;
    virtual void Hide() = 0;
    virtual void Destroy() = 0;

    virtual void Render(const void* pixels) = 0;

    // Enables temporary full-screen input capture (e.g. drawing a garland).
    virtual void SetInteractionCapture(bool active) { (void)active; }

    virtual int GetWidth() const = 0;
    virtual int GetHeight() const = 0;
};
