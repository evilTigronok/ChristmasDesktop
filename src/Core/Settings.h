#pragma once

struct RenderSettings
{
    int snowAmount = 250;
    int effectOpacity = 100;

    bool snowEnabled = true;
    bool garlandEnabled = true;
    bool snowGroundEnabled = true;

    int garlandMode = 1;
    int garlandPalette = 0;
    bool garlandCreated = false;

    bool characterEnabled = true;
    bool characterCreated = false;
    int characterSpeed = 90;
};
