// Where the plugin starts. Windows calls DllMain when the game's plugin loader loads hardway.asi
// (an .asi file is an ordinary DLL with another extension).
#include "common.h"
#include "hooks.h"
#include "log.h"
#include "settings.h"
#include "textures.h"
#include "capture.h"
#include "watcher.h"
#include "blood_pass.h"

// The game's crash reporter may clear its folder; keep a copy of every dump next to the plugin.
// Returns how many were copied, or -1 when there is no LOCALAPPDATA.
static int RescueCrashDumps()
{
    char appData[MAX_PATH] = {};
    if (!GetEnvironmentVariableA("LOCALAPPDATA", appData, MAX_PATH))
        return -1;

    char from[MAX_PATH], pattern[MAX_PATH], to[MAX_PATH];
    _snprintf_s(from, _TRUNCATE, "%s\\WWE 2K26\\CrashReporter\\Crashes\\reports", appData);
    _snprintf_s(pattern, _TRUNCATE, "%s\\*.dmp", from);
    _snprintf_s(to, _TRUNCATE, "%s\\crashdumps", PluginFolder());

    WIN32_FIND_DATAA found;
    HANDLE search = FindFirstFileA(pattern, &found);
    if (search == INVALID_HANDLE_VALUE)
        return 0;

    CreateDirectoryA(to, nullptr);
    int copied = 0;
    do
    {
        char source[MAX_PATH], target[MAX_PATH];
        _snprintf_s(source, _TRUNCATE, "%s\\%s", from, found.cFileName);
        _snprintf_s(target, _TRUNCATE, "%s\\%s", to, found.cFileName);
        if (CopyFileA(source, target, TRUE /* do not overwrite */))
            ++copied;
    } while (FindNextFileA(search, &found));
    FindClose(search);
    return copied;
}

// Makes a throw-away device and logs what it finds. Changes nothing; useful in bug reports.
static void LookAtDirect3D()
{
    HMODULE d3d12 = GetModuleHandleA("d3d12.dll");
    if (d3d12)
    {
        Log("B2: the game already has d3d12.dll at %p", d3d12);
    }
    else
    {
        Log("B2: d3d12.dll is not loaded yet - the game has not started drawing");
        d3d12 = LoadLibraryA("d3d12.dll");
        if (!d3d12)
        {
            Log("B2: d3d12.dll could not be loaded at all - stopping");
            return;
        }
        Log("B2: loaded d3d12.dll ourselves");
    }

    auto createDevice = (PFN_D3D12_CREATE_DEVICE)GetProcAddress(d3d12, "D3D12CreateDevice");
    if (!createDevice)
    {
        Log("B2: no D3D12CreateDevice export - stopping");
        return;
    }
    ID3D12Device* device = nullptr;
    HRESULT hr = createDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device));
    if (FAILED(hr) || !device)
    {
        Log("B2: our own device was refused (0x%08lX)", hr);
        return;
    }

    void** table = *(void***)device;
    Log("B2: our device %p, its method table at %p", device, table);
    Log("B2:   CreateCommittedResource    -> %p", table[DeviceSlot::CreateCommittedResource]);
    Log("B2:   CreateDescriptorHeap       -> %p", table[DeviceSlot::CreateDescriptorHeap]);
    Log("B2:   CreateShaderResourceView   -> %p", table[DeviceSlot::CreateShaderResourceView]);
    Log("B2:   CreateGraphicsPipelineState-> %p", table[DeviceSlot::CreateGraphicsPipelineState]);

    D3D12_FEATURE_DATA_D3D12_OPTIONS options = {};
    if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options))))
        Log("B2:   resource binding tier %d", options.ResourceBindingTier);

    device->Release();
    Log("B2: done. Nothing in the game was hooked or changed.");
}

// The regular summary in the log: what was seen and done so far.
static void ReportTally()
{
    ReportWatcher();
    ReportPass();
    ReportTextureCounts();
    ReportCapture();
    ReportShapes();
}

static DWORD WINAPI PluginThread(void*)
{
    const int rescuedDumps = RescueCrashDumps();

    char host[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, host, MAX_PATH);

    // Two copies of the plugin in one game would fight over the hooks: the second one stays idle.
    HANDLE once = CreateMutexA(nullptr, TRUE, "Local\\HARDWAY_plugin_once");
    const bool secondCopy = once && GetLastError() == ERROR_ALREADY_EXISTS;
    Log("  process  : pid %lu    this copy %s the device", GetCurrentProcessId(), secondCopy ? "does NOT own" : "OWNS");
    if (secondCopy)
    {
        Log("a second copy of this plugin was loaded - it stays idle so the first one owns the device");
        return 0;
    }

    Log("================================================================");
    Log("THE HARDWAY PACK plugin loaded (formerly BLOODIT)");
    Log("  host    : %s", host);
    Log("  plugin  : %s", PluginFolder());
    Log("  settings: %s", IniPath());
    if (rescuedDumps > 0)
        Log("  CRASH DUMP(S) RESCUED: %d copied to Plugins\\crashdumps - send the newest one with a bug report", rescuedDumps);
    else if (rescuedDumps == 0)
        Log("  no crash dumps waiting");

    const int enabled = ReadIni("Hook", "Enabled", 0);
    Log("  [Hook] Enabled = %d%s", enabled, enabled ? "" : "   (B2 is off - set it to 1 to watch Direct3D)");
    if (enabled)
    {
        const int delay = ReadIni("Hook", "DelayMs", 8000);
        Log("B2: waiting %d ms for the game to get going...", delay);
        Sleep(delay);
        LookAtDirect3D();

        if (!ReadIni("Hook", "Intercept", 0))
        {
            Log("B3a: [Hook] Intercept = 0, so nothing is hooked");
        }
        else
        {
            LoadSettings();
            Log("B4a: [Capture] Enabled = %d, up to %d file(s), at most one every %d ms",
                g_settings.capture, g_settings.captureMaxFiles, g_settings.captureEveryMs);
            Log("B3c: [Blood] MapScale = %d%s", g_settings.mapScale,
                g_settings.mapScale > 1 ? "  (the blood map will be made bigger)" : "  (off)");

            if (InstallHooks())
            {
                const int every = ReadIni("Hook", "ReportEverySeconds", 120);
                const int total = ReadIni("Hook", "WatchSeconds", 1800);
                Log("B3a: watching, with a tally every %d s for up to %d s...", every, total);
                // The hooks work for as long as the game runs; only these reports stop after `total`.
                for (int seconds = 0; every > 0 && seconds < total; seconds += every)
                {
                    Sleep(every * 1000);
                    ReportTally();
                }
            }
        }
    }
    Log("plugin finished its start-up and is idle. The game is untouched.");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void*)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(self);
        InitLog(self);
        // DllMain must return quickly and must not touch Direct3D, so the work happens on a thread.
        if (HANDLE thread = CreateThread(nullptr, 0, PluginThread, nullptr, 0, nullptr))
            CloseHandle(thread);
    }
    return TRUE;
}
