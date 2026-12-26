#include "textures.h"
#include "hooks.h"
#include "log.h"
#include "settings.h"
#include "watcher.h"

static HRESULT(STDMETHODCALLTYPE* Orig_CreateCommittedResource)(ID3D12Device*, const D3D12_HEAP_PROPERTIES*,
    D3D12_HEAP_FLAGS, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**);
static HRESULT(STDMETHODCALLTYPE* Orig_CreatePlacedResource)(ID3D12Device*, ID3D12Heap*, UINT64,
    const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**);

static DWORD g_startTick;
static volatile long g_committedCalls, g_placedCalls, g_mapsEnlarged, g_mapsMadeHiRes, g_candidates;

// The last 64 working maps (a ring: new ones overwrite the oldest).
static ID3D12Resource* volatile g_workingMaps[64];
static volatile long g_workingMapCount;

double SecondsSinceHooked() { return (GetTickCount() - g_startTick) / 1000.0; }

// ---------------------------------------------------------------- list of texture shapes (for the log)

// The shapes were how the blood textures were found in the first place: write down every kind of texture
// the game makes, then look at what appears when a match starts or somebody begins to bleed.
struct Shape
{
    UINT64 width;
    UINT height, depth;
    DXGI_FORMAT format;
    D3D12_RESOURCE_FLAGS flags;
    UINT mips;
    bool placed;            // made inside a memory pool (CreatePlacedResource)
    long timesMade;
    DWORD firstSeen;        // ms since the hooks went in
};

static const int kMaxShapes = 256;
static Shape g_shapes[kMaxShapes];
static int g_shapeCount;
static CRITICAL_SECTION g_shapeLock;
static volatile bool g_listShapes;

void StartListingShapes() { g_listShapes = true; }

static const char* FormatName(DXGI_FORMAT format)
{
    switch (format)
    {
    case DXGI_FORMAT_R8G8B8A8_UNORM: return "RGBA8_UNORM";
    case DXGI_FORMAT_R16G16_FLOAT:   return "RG16F";
    case DXGI_FORMAT_R8G8_UNORM:     return "R8G8_UNORM  (TWO CHANNEL)";
    case DXGI_FORMAT_R8_UNORM:       return "R8_UNORM    (ONE CHANNEL)";
    case DXGI_FORMAT_BC1_UNORM:      return "BC1_UNORM";
    case DXGI_FORMAT_BC3_UNORM:      return "BC3_UNORM";
    case DXGI_FORMAT_BC4_UNORM:      return "BC4_UNORM   (ONE CHANNEL)";
    case DXGI_FORMAT_BC4_SNORM:      return "BC4_SNORM   (ONE CHANNEL)";
    case DXGI_FORMAT_BC5_UNORM:      return "BC5_UNORM   (TWO CHANNEL)";
    case DXGI_FORMAT_BC7_UNORM:      return "BC7_UNORM";
    default:                         return "other";
    }
}

static bool IsInterestingShape(const D3D12_RESOURCE_DESC& d)
{
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.Width < 128 || d.Height < 128 || d.DepthOrArraySize > 32)
        return false;
    if (d.Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS))
        return true;
    return d.Format == DXGI_FORMAT_R8G8_UNORM || d.Format == DXGI_FORMAT_R8_UNORM || d.Format == DXGI_FORMAT_BC4_UNORM
        || d.Format == DXGI_FORMAT_BC4_SNORM || d.Format == DXGI_FORMAT_BC5_UNORM;
}

static void NoteShape(const D3D12_RESOURCE_DESC* desc, bool placed)
{
    if (!g_listShapes || !desc || !IsInterestingShape(*desc))
        return;

    Shape shape;
    {
        ScopedLock lock(g_shapeLock);
        for (int i = 0; i < g_shapeCount; ++i)
        {
            Shape& s = g_shapes[i];
            if (s.width == desc->Width && s.height == desc->Height && s.mips == desc->MipLevels && s.format == desc->Format
                && s.flags == desc->Flags && s.depth == desc->DepthOrArraySize && s.placed == placed)
            {
                ++s.timesMade;
                return;
            }
        }
        if (g_shapeCount == kMaxShapes)
            return;
        shape = { desc->Width, desc->Height, desc->DepthOrArraySize, desc->Format, desc->Flags, desc->MipLevels,
                  placed, 1, GetTickCount() - g_startTick };
        g_shapes[g_shapeCount++] = shape;
    }
    Log("B3b: NEW shape at %5.1f s : %llu x %u x%-3u %-26s mips %-2u flags 0x%X  %s%s%s", shape.firstSeen / 1000.0,
        shape.width, shape.height, shape.depth, FormatName(shape.format), shape.mips, shape.flags,
        placed ? "[FROM A POOL]" : "",
        (shape.flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) ? "  [RENDER TARGET]" : "",
        (shape.flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) ? "  [GPU-WRITABLE]" : "");
}

void ReportShapes()
{
    static Shape copy[kMaxShapes];      // only the report thread uses it
    int count;
    {
        ScopedLock lock(g_shapeLock);
        count = g_shapeCount;
        memcpy(copy, g_shapes, count * sizeof(Shape));
    }
    Log("B3b: %d distinct shape(s) seen --------------------------------", count);
    for (int i = 0; i < count; ++i)
    {
        const Shape& s = copy[i];
        const bool writable = s.flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
        Log("B3b:   %5.1f s  %llu x %u x%-3u %-26s mips %-2u flags 0x%-3X %-13s made %ld time(s)%s", s.firstSeen / 1000.0,
            s.width, s.height, s.depth, FormatName(s.format), s.mips, s.flags, s.placed ? "[FROM A POOL]" : "",
            s.timesMade, writable ? "  <- the GPU can write to this one" : "");
    }
}

void ReportTextureCounts()
{
    Log("B3a: %ld committed + %ld placed call(s) came through us; %ld blood map(s) enlarged",
        g_committedCalls, g_placedCalls, g_mapsEnlarged);
}

// ------------------------------------------------------------------------------------ working blood maps

static bool LooksLikeWorkingMap(const D3D12_RESOURCE_DESC* d)
{
    return d && d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D && d->Width == 256 && d->Height == 256
        && d->MipLevels == 1 && d->DepthOrArraySize == 1 && d->Format == DXGI_FORMAT_R8G8B8A8_UNORM
        && (d->Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
}

bool IsWorkingBloodMap(ID3D12Resource* resource)
{
    if (!resource)
        return false;
    for (ID3D12Resource* map : g_workingMaps)
    {
        if (map != resource)
            continue;
        // The address may have been reused for something else since: ask what it is now.
        const D3D12_RESOURCE_DESC d = resource->GetDesc();
        if (d.Width == 256 && d.Height == 256 && d.Format == DXGI_FORMAT_R8G8B8A8_UNORM)
            return true;
    }
    return false;
}

// ------------------------------------------------------------------------------------------------- hooks

static HRESULT STDMETHODCALLTYPE Hook_CreateCommittedResource(ID3D12Device* device, const D3D12_HEAP_PROPERTIES* heap,
    D3D12_HEAP_FLAGS heapFlags, const D3D12_RESOURCE_DESC* desc, D3D12_RESOURCE_STATES state,
    const D3D12_CLEAR_VALUE* clear, REFIID iid, void** result)
{
    CountUp(g_committedCalls);
    D3D12_RESOURCE_DESC bigger;

    if (LooksLikeWorkingMap(desc))
    {
        const long n = CountUp(g_mapsEnlarged);
        if (g_settings.mapScale < 2)
        {
            if (n <= 12)
                Log("B3c: DRY RUN - would have enlarged this one: %llu x %u x%u  flags 0x%X  at %5.1f s",
                    desc->Width, desc->Height, desc->DepthOrArraySize, desc->Flags, SecondsSinceHooked());
        }
        else
        {
            bigger = *desc;
            bigger.Width = 256u * g_settings.mapScale;
            bigger.Height = 256u * g_settings.mapScale;
            if (n <= 8)
                Log("B3c: blood map %llu x %u asked for -> giving it %llu x %u", desc->Width, desc->Height, bigger.Width, bigger.Height);
            desc = &bigger;
        }
    }

    // HiRes: the wrestlers' own blood textures. The game believes it got the size it asked for;
    // hires.cpp corrects the game's drawing areas to match.
    if (g_settings.hiRes > 1 && LooksLikeWrestlerBlood(desc, 1))
    {
        bigger = *desc;
        bigger.Width = desc->Width * g_settings.hiRes;
        bigger.Height = desc->Height * g_settings.hiRes;
        if (CountUp(g_mapsMadeHiRes) <= 16)
            Log("HIRES: persistent blood map %llu x %u -> %llu x %u (%u mips) at %5.1f s", desc->Width, desc->Height,
                bigger.Width, bigger.Height, bigger.MipLevels, SecondsSinceHooked());
        desc = &bigger;
    }

    NoteShape(desc, false);
    const bool workingMap = LooksLikeWorkingMap(desc);

    const HRESULT hr = Orig_CreateCommittedResource(device, heap, heapFlags, desc, state, clear, iid, result);
    if (FAILED(hr) || !result || !*result || !desc)
        return hr;

    NoteWrestlerBlood((ID3D12Resource*)*result, *desc);
    if (workingMap)
    {
        g_workingMaps[(CountUp(g_workingMapCount) - 1) & 63] = (ID3D12Resource*)*result;
        NoteWorkingMap();
    }

    if (g_listShapes && desc->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D && desc->MipLevels == 1
        && (desc->Format == DXGI_FORMAT_R8G8B8A8_UNORM || desc->Format == DXGI_FORMAT_B8G8R8A8_UNORM)
        && (desc->Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS))
        && desc->Width <= 2048 && desc->Height <= 2048)
    {
        const long n = CountUp(g_candidates);
        if (n <= 40)
            Log("B3b: CANDIDATE #%ld at %5.1f s : %llu x %u x%u four-channel, %s, at %p", n, SecondsSinceHooked(),
                desc->Width, desc->Height, desc->DepthOrArraySize,
                (desc->Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) ? "GPU-writable" : "render target", *result);
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_CreatePlacedResource(ID3D12Device* device, ID3D12Heap* heap, UINT64 offset,
    const D3D12_RESOURCE_DESC* desc, D3D12_RESOURCE_STATES state, const D3D12_CLEAR_VALUE* clear, REFIID iid, void** result)
{
    CountUp(g_placedCalls);
    NoteShape(desc, true);
    return Orig_CreatePlacedResource(device, heap, offset, desc, state, clear, iid, result);
}

bool InstallTextureHooks(ID3D12Device* device)
{
    InitializeCriticalSection(&g_shapeLock);
    g_startTick = GetTickCount();
    if (!Hook(device, DeviceSlot::CreateCommittedResource, Hook_CreateCommittedResource, &Orig_CreateCommittedResource, "CreateCommittedResource"))
        return false;
    Hook(device, DeviceSlot::CreatePlacedResource, Hook_CreatePlacedResource, &Orig_CreatePlacedResource, "CreatePlacedResource");
    return true;
}
