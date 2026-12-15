#pragma once

struct RenderSettings
{
    int snowAmount = 250;
    int effectOpacity = 100;

    // Wind direction relative to vertical snowfall: -90 (left) to +90 (right).
    int windDirectionDegrees = 0;
    int windSpeed = 0;

    bool snowEnabled = true;
    bool garlandEnabled = true;
    bool snowGroundEnabled = true;

    int garlandMode = 1;
    int garlandPalette = 0;
    bool garlandCreated = false;

    bool characterEnabled = true;
    bool characterCreated = false;
    int characterSpeed = 90;

    bool treeEnabled = true;
    int treeXPosition = 100; // 0 = left, 100 = right
    int treeSizePercent = 100; // 50..150
    bool treeDecorationsEnabled = true;
    bool treeGarlandEnabled = true;
};
