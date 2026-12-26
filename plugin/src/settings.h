// Everything that can be set in hardway.ini. The F4 menu changes some of these while the game runs.
#pragma once

struct Settings
{
    // [Blood]
    int mapScale = 1;               // developer test: enlarge the game's 256x256 working blood maps
    int hiRes = 1;                  // 1-4: make the wrestlers' blood textures this many times bigger

    // [Capture] - developer tool, saves the blood maps the game uploads
    int capture = 1;
    int captureMaxFiles = 30;
    int captureEveryMs = 1500;

    // [Pass] - the mod's own blood
    int passEnabled = 1;
    int tickMs = 100;               // how often the blood is updated
    int drySeconds = 150;
    int flow = 1;                   // drips
    int film = 0;                   // thin streams (the liquid film simulation)
    int filmSteps = 20;             // stream speed
    int rebleed = 1;
    int headFlowDir = 1;            // which way "down" is in the texture when gravity is not known
    int bodyFlowDir = 1;
    int flowSpeedPercent = 100;
    int gravity = 1;                // use the real "down", measured by the .cak's shaders
    int drops = 1;                  // falling drops (experimental)
    int dropGravityTenths = 60;     // tenths of a metre per second squared
    int dropSizeTenthMm = 12;       // tenths of a millimetre
    int worldUnitsPerMetre = 100;

    float DropGravity() const { return dropGravityTenths / 10.0f * worldUnitsPerMetre; }      // world units / s^2
    float DropRadius() const { return dropSizeTenthMm / 10000.0f * worldUnitsPerMetre; }      // world units
};

extern Settings g_settings;

int ReadIni(const char* section, const char* key, int fallback);
void LoadSettings();
void SaveMenuSettings();    // writes back what the F4 menu can change
