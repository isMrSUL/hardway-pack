#include "settings.h"
#include "log.h"

Settings g_settings;

int ReadIni(const char* section, const char* key, int fallback)
{
    return (int)GetPrivateProfileIntA(section, key, fallback, IniPath());
}

static void Load(const char* section, const char* key, int& value)
{
    value = ReadIni(section, key, value);
}

void LoadSettings()
{
    Settings& s = g_settings;

    Load("Blood", "MapScale", s.mapScale);
    Load("Blood", "HiRes", s.hiRes);
    if (s.hiRes < 1 || s.hiRes > 4)
        s.hiRes = 1;

    Load("Capture", "Enabled", s.capture);
    Load("Capture", "MaxFiles", s.captureMaxFiles);
    Load("Capture", "EveryMs", s.captureEveryMs);

    Load("Pass", "Enabled", s.passEnabled);
    Load("Pass", "TickMs", s.tickMs);
    Load("Pass", "DrySeconds", s.drySeconds);
    Load("Pass", "Flow", s.flow);
    Load("Pass", "Film", s.film);
    Load("Pass", "FilmSteps", s.filmSteps);
    Load("Pass", "Rebleed", s.rebleed);
    Load("Pass", "HeadFlowDir", s.headFlowDir);
    Load("Pass", "BodyFlowDir", s.bodyFlowDir);
    Load("Pass", "FlowSpeedPercent", s.flowSpeedPercent);
    Load("Pass", "Gravity", s.gravity);
    Load("Pass", "Drops", s.drops);
    Load("Pass", "DropGravityTenths", s.dropGravityTenths);
    Load("Pass", "DropSizeTenthMm", s.dropSizeTenthMm);
    Load("Pass", "WorldUnitsPerMetre", s.worldUnitsPerMetre);
}

void SaveMenuSettings()
{
    const struct { const char* key; int value; } values[] = {
        { "Film", g_settings.film },
        { "FilmSteps", g_settings.filmSteps },
        { "Rebleed", g_settings.rebleed },
        { "DrySeconds", g_settings.drySeconds },
        { "Flow", g_settings.flow },
        { "FlowSpeedPercent", g_settings.flowSpeedPercent },
        { "Gravity", g_settings.gravity },
        { "Enabled", g_settings.passEnabled },
    };
    for (const auto& v : values)
    {
        char text[32];
        _snprintf_s(text, _TRUNCATE, "%d", v.value);
        WritePrivateProfileStringA("Pass", v.key, text, IniPath());
    }
}
