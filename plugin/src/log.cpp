#include "log.h"
#include <cstdarg>

static char g_pluginFolder[MAX_PATH];
static char g_logPath[MAX_PATH];
static char g_iniPath[MAX_PATH];
static CRITICAL_SECTION g_logLock;
static bool g_logReady = false;

const char* PluginFolder() { return g_pluginFolder; }
const char* IniPath() { return g_iniPath; }

void InitLog(HMODULE self)
{
    GetModuleFileNameA(self, g_pluginFolder, MAX_PATH);
    if (char* slash = strrchr(g_pluginFolder, '\\'))
        *slash = 0;
    _snprintf_s(g_logPath, _TRUNCATE, "%s\\hardway.log", g_pluginFolder);
    _snprintf_s(g_iniPath, _TRUNCATE, "%s\\hardway.ini", g_pluginFolder);
    InitializeCriticalSection(&g_logLock);
    g_logReady = true;
}

void Log(const char* format, ...)
{
    char text[1024];
    va_list args;
    va_start(args, format);
    _vsnprintf_s(text, _TRUNCATE, format, args);
    va_end(args);

    if (!g_logReady)
        return;

    // The file is opened and closed for every line, so nothing is lost if the game crashes.
    ScopedLock lock(g_logLock);
    FILE* file = nullptr;
    if (fopen_s(&file, g_logPath, "a") == 0 && file)
    {
        SYSTEMTIME now;
        GetLocalTime(&now);
        fprintf(file, "[%02d:%02d:%02d.%03d] %s\n", now.wHour, now.wMinute, now.wSecond, now.wMilliseconds, text);
        fclose(file);
    }
}
