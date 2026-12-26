// hardway.log, plus the folder the plugin lives in.
#pragma once
#include "common.h"

void InitLog(HMODULE self);

// printf-style. Every line gets a time stamp. Safe to call from any thread.
void Log(const char* format, ...);

const char* PluginFolder();   // ...\WWE 2K26\Plugins
const char* IniPath();        // ...\WWE 2K26\Plugins\hardway.ini
