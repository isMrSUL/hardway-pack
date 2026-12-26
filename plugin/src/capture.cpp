#include "capture.h"
#include "hooks.h"
#include "log.h"
#include "settings.h"
#include "textures.h"
#include "watcher.h"

static void(STDMETHODCALLTYPE* Orig_CopyTextureRegion)(ID3D12GraphicsCommandList*, const D3D12_TEXTURE_COPY_LOCATION*,
    UINT, UINT, UINT, const D3D12_TEXTURE_COPY_LOCATION*, const D3D12_BOX*);
static void(STDMETHODCALLTYPE* Orig_CopyResource)(ID3D12GraphicsCommandList*, ID3D12Resource*, ID3D12Resource*);

static volatile long g_regionCopies, g_wholeCopies, g_filesSaved;
static long g_lastSaveMs = -100000;

void ReportCapture()
{
    Log("B4a: %ld copy(ies) into blood maps from CPU uploads, %ld whole-resource copy(ies), %ld captured",
        g_regionCopies, g_wholeCopies, g_filesSaved);
}

// Writes the pixels of one upload to Plugins\captures\*.bmap:
// "BLDMAP01", then six numbers (width, height, x, y, milliseconds, id of the map), then RGBA pixels.
static void SaveBloodMap(ID3D12Resource* map, UINT x, UINT y, const D3D12_TEXTURE_COPY_LOCATION& source, const D3D12_BOX* box)
{
    if (g_filesSaved >= g_settings.captureMaxFiles)
        return;
    const long now = (long)(SecondsSinceHooked() * 1000.0);
    if (now - g_lastSaveMs < g_settings.captureEveryMs)
        return;

    const D3D12_SUBRESOURCE_FOOTPRINT& area = source.PlacedFootprint.Footprint;
    const UINT left = box ? box->left : 0, top = box ? box->top : 0;
    const UINT right = box ? box->right : area.Width, bottom = box ? box->bottom : area.Height;
    g_lastSaveMs = now;

    if (area.Format != DXGI_FORMAT_R8G8B8A8_UNORM || left >= right || top >= bottom || right > area.Width
        || bottom > area.Height || area.Width > 4096 || area.Height > 4096)
    {
        Log("B4a: copy into a blood map in an unexpected shape (format %u, %ux%u, box %u..%u x %u..%u) - not captured",
            area.Format, area.Width, area.Height, left, right, top, bottom);
        return;
    }

    D3D12_HEAP_PROPERTIES heap = {};
    D3D12_HEAP_FLAGS heapFlags = {};
    if (FAILED(source.pResource->GetHeapProperties(&heap, &heapFlags)) || heap.Type != D3D12_HEAP_TYPE_UPLOAD)
    {
        Log("B4a: the source of a blood-map copy is not an upload heap (type %d) - not captured", heap.Type);
        return;
    }

    const UINT64 offset = source.PlacedFootprint.Offset;
    const D3D12_RANGE readRange = { (SIZE_T)offset, (SIZE_T)(offset + (UINT64)area.RowPitch * area.Height) };
    uint8_t* memory = nullptr;
    if (FAILED(source.pResource->Map(0, &readRange, (void**)&memory)) || !memory)
    {
        Log("B4a: could not map the upload buffer - not captured");
        return;
    }
    const UINT width = right - left, height = bottom - top;
    const SIZE_T rowBytes = (SIZE_T)width * 4, totalBytes = rowBytes * height;
    uint8_t* pixels = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, totalBytes);
    if (pixels)
        for (UINT row = 0; row < height; ++row)
            memcpy(pixels + rowBytes * row, memory + offset + (SIZE_T)area.RowPitch * (top + row) + left * 4, rowBytes);
    const D3D12_RANGE nothingWritten = {};
    source.pResource->Unmap(0, &nothingWritten);
    if (!pixels)
        return;

    const long number = CountUp(g_filesSaved);
    char folder[MAX_PATH], path[MAX_PATH];
    _snprintf_s(folder, _TRUNCATE, "%s\\captures", PluginFolder());
    CreateDirectoryA(folder, nullptr);
    _snprintf_s(path, _TRUNCATE, "%s\\map_%03ld_%07ldms_%ux%u_at%u_%u.bmap", folder, number, now, width, height, x, y);

    FILE* file = nullptr;
    if (fopen_s(&file, path, "wb") == 0 && file)
    {
        const uint32_t header[6] = { width, height, x, y, (uint32_t)now, (uint32_t)(uintptr_t)map };
        fwrite("BLDMAP01", 1, 8, file);
        fwrite(header, 4, 6, file);
        fwrite(pixels, 1, totalBytes, file);
        fclose(file);
        Log("B4a: CAPTURED blood map #%ld at %5.1f s: %ux%u written at (%u,%u) into %p -> %s", number, now / 1000.0,
            width, height, x, y, map, path);
    }
    HeapFree(GetProcessHeap(), 0, pixels);
}

static void STDMETHODCALLTYPE Hook_CopyResource(ID3D12GraphicsCommandList* list, ID3D12Resource* to, ID3D12Resource* from)
{
    if (g_settings.capture && IsWorkingBloodMap(to))
    {
        const long n = CountUp(g_wholeCopies);
        if (n <= 8)
            Log("B4a: a WHOLE-RESOURCE copy into a blood map #%ld (from %p) - content arrives this way too", n, from);
    }
    Orig_CopyResource(list, to, from);
    NoteCopyIntoBlood(to, from, "CopyResource");
}

static void STDMETHODCALLTYPE Hook_CopyTextureRegion(ID3D12GraphicsCommandList* list, const D3D12_TEXTURE_COPY_LOCATION* to,
    UINT x, UINT y, UINT z, const D3D12_TEXTURE_COPY_LOCATION* from, const D3D12_BOX* box)
{
    if (g_settings.capture && to && from && to->Type == D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX && IsWorkingBloodMap(to->pResource))
    {
        const bool upload = from->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        const long n = CountUp(g_regionCopies);
        if (n <= 8)
            Log("B4a: copy INTO a blood map #%ld: at (%u,%u), source is a %s%s", n, x, y,
                upload ? "buffer (CPU-filled upload)" : "texture", box ? ", partial box" : "");
        if (upload)
            SaveBloodMap(to->pResource, x, y, *from, box);
    }
    Orig_CopyTextureRegion(list, to, x, y, z, from, box);
    if (to)
        NoteCopyIntoBlood(to->pResource, from ? from->pResource : nullptr, "CopyTextureRegion");
}

void InstallCaptureHooks(ID3D12Device* device)
{
    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    if (SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))
        && SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_PPV_ARGS(&list))))
    {
        Hook(list, ListSlot::CopyTextureRegion, Hook_CopyTextureRegion, &Orig_CopyTextureRegion, "CopyTextureRegion");
        Hook(list, ListSlot::CopyResource, Hook_CopyResource, &Orig_CopyResource, "CopyResource");
        list->Close();
    }
    else
    {
        Log("B4a: could not make a command list to find CopyTextureRegion - capture is off");
    }
    SafeRelease(list);
    SafeRelease(allocator);
}
