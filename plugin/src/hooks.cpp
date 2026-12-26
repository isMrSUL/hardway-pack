#include "hooks.h"
#include "log.h"
#include "settings.h"
#include "textures.h"
#include "capture.h"
#include "watcher.h"
#include "blood_pass.h"

thread_local bool OurOwnCalls::s_active = false;

bool HookSlot(void* object, int slot, void* replacement, void** original, const char* name)
{
    void** table = *(void***)object;
    void** entry = &table[slot];
    *original = *entry;

    DWORD protection = 0;
    if (!VirtualProtect(entry, sizeof(void*), PAGE_READWRITE, &protection))
    {
        Log("B3a: %s could not be made writable - not hooking it", name);
        return false;
    }
    *entry = replacement;
    VirtualProtect(entry, sizeof(void*), protection, &protection);
    Log("B3a: hooked %s (was at %p)", name, *original);
    return true;
}

bool InstallHooks()
{
    HMODULE d3d12 = GetModuleHandleA("d3d12.dll");
    if (!d3d12)
    {
        Log("B3a: d3d12.dll is not loaded - nothing to hook");
        return false;
    }
    auto createDevice = (PFN_D3D12_CREATE_DEVICE)GetProcAddress(d3d12, "D3D12CreateDevice");
    if (!createDevice)
    {
        Log("B3a: no D3D12CreateDevice");
        return false;
    }
    ID3D12Device* device = nullptr;
    HRESULT hr = createDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device));
    if (FAILED(hr) || !device)
    {
        Log("B3a: our own device was refused (0x%08lX)", hr);
        return false;
    }
    Log("B3a: method table %p", *(void**)device);

    bool ok = InstallTextureHooks(device);
    if (ok)
    {
        if (g_settings.capture)
            InstallCaptureHooks(device);
        InstallWatchHooks(device);
        InstallPassHooks(device);
    }
    device->Release();
    if (!ok)
        return false;

    StartListingShapes();
    Log("B3a: hooked. Every call passes through us and straight on to the original.");
    Log("B3b: now watching for textures a blood map could be. The ones that appear LATE - when a");
    Log("B3b: match starts or someone first bleeds - are the ones that matter.");
    return true;
}
