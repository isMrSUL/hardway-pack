#include "viewer.h"
#include "gpu.h"
#include "log.h"
#include "watcher.h"
#include <vector>

static const int kFrames = 4, kMaxTextures = 32;    // as in blood_pass.cpp
static const UINT64 kBufferBytes = 8 * 1024 * 1024;

struct Picture
{
    ID3D12Resource* buffer;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint;
    int wrestler;
    bool head;
    int number;
    DWORD milliseconds;
};

static volatile long g_recording;
static char g_folder[MAX_PATH];
static int g_number;
static DWORD g_startTick;
static LARGE_INTEGER g_lastPicture;
static ID3D12Resource* g_buffers[kFrames][kMaxTextures];
static std::vector<Picture> g_waiting[kFrames];
static long g_saved;

long PicturesSaved() { return g_saved; }

static DWORD WINAPI HotkeyThread(void*)
{
    bool wasDown = false;
    for (;;)
    {
        Sleep(40);
        const bool down = (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
        if (down && !wasDown)
        {
            if (!g_recording)
            {
                SYSTEMTIME now;
                GetLocalTime(&now);
                char parent[MAX_PATH];
                _snprintf_s(parent, _TRUNCATE, "%s\\bloodviewer", PluginFolder());
                CreateDirectoryA(parent, nullptr);
                _snprintf_s(g_folder, _TRUNCATE, "%s\\rec_%02d%02d%02d", parent, now.wHour, now.wMinute, now.wSecond);
                CreateDirectoryA(g_folder, nullptr);
                g_number = 0;
                g_startTick = GetTickCount();
                g_recording = 1;
                Beep(880, 120);
                Log("VIEWER: F6 - recording ON -> %s", g_folder);
            }
            else
            {
                g_recording = 0;
                Beep(440, 120);
                Beep(330, 120);
                Log("VIEWER: F6 - recording OFF (%ld picture(s) saved so far)", g_saved);
            }
        }
        wasDown = down;
    }
}

void StartViewerHotkey()
{
    if (HANDLE thread = CreateThread(nullptr, 0, HotkeyThread, nullptr, 0, nullptr))
        CloseHandle(thread);
}

bool StartPictures(LARGE_INTEGER now, LARGE_INTEGER perSecond)
{
    if (!g_recording || (g_lastPicture.QuadPart && now.QuadPart - g_lastPicture.QuadPart < perSecond.QuadPart))
        return false;
    ++g_number;
    g_lastPicture = now;
    return true;
}

D3D12_RESOURCE_STATES RecordPicture(ID3D12GraphicsCommandList* list, int frame, int index, ID3D12Resource* map, const D3D12_RESOURCE_DESC& desc)
{
    const auto drawn = D3D12_RESOURCE_STATE_RENDER_TARGET, copied = D3D12_RESOURCE_STATE_COPY_SOURCE;
    ID3D12Resource*& buffer = g_buffers[frame][index];
    if (!buffer)
        buffer = CreateResource(GameDevice(), D3D12_HEAP_TYPE_READBACK, BufferDesc(kBufferBytes), D3D12_RESOURCE_STATE_COPY_DEST, nullptr);
    if (!buffer)
        return drawn;

    Picture p = {};
    UINT64 bytes = 0;
    GameDevice()->GetCopyableFootprints(&desc, 0, 1, 0, &p.footprint, nullptr, nullptr, &bytes);
    if (bytes > kBufferBytes)
        return drawn;

    Transition(list, map, drawn, copied);
    D3D12_TEXTURE_COPY_LOCATION to = {};
    to.pResource = buffer;
    to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    to.PlacedFootprint = p.footprint;
    const D3D12_TEXTURE_COPY_LOCATION from = Subresource0(map);
    list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);

    p.buffer = buffer;
    p.wrestler = WrestlerOf(map);
    p.head = desc.Width == desc.Height;
    p.number = g_number;
    p.milliseconds = GetTickCount() - g_startTick;
    g_waiting[frame].push_back(p);
    return copied;
}

// Most of a blood texture is empty, so rows are stored as "skip N pixels, then M pixels follow".
static void WriteRow(FILE* file, const uint32_t* row, UINT width)
{
    const auto empty = [](uint32_t pixel) { return (pixel & 0xff00ff00) == 0; };     // green and alpha both 0
    for (UINT x = 0; x < width;)
    {
        uint32_t skip = 0, run = 0;
        while (x + skip < width && empty(row[x + skip]))
            ++skip;
        while (x + skip + run < width && !empty(row[x + skip + run]))
            ++run;
        fwrite(&skip, 4, 1, file);
        fwrite(&run, 4, 1, file);
        if (run)
            fwrite(row + x + skip, 4, run, file);
        x += skip + run;
    }
}

static void SavePicture(const Picture& p)
{
    const D3D12_SUBRESOURCE_FOOTPRINT& f = p.footprint.Footprint;
    const uint8_t* memory = nullptr;
    const D3D12_RANGE all = { 0, (SIZE_T)f.RowPitch * f.Height }, nothing = {};
    if (FAILED(p.buffer->Map(0, &all, (void**)&memory)) || !memory)
        return;
    char path[MAX_PATH];
    _snprintf_s(path, _TRUNCATE, "%s\\w%d_%s_%05d.bv", g_folder, p.wrestler, p.head ? "head" : "body", p.number);
    FILE* file = nullptr;
    if (fopen_s(&file, path, "wb") == 0 && file)
    {
        const uint32_t header[7] = { 0x56444c42 /* "BLDV" */, f.Width, f.Height, (uint32_t)p.wrestler, p.head ? 1u : 0u, (uint32_t)p.number, p.milliseconds };
        fwrite(header, 4, 7, file);
        for (UINT y = 0; y < f.Height; ++y)
            WriteRow(file, (const uint32_t*)(memory + (SIZE_T)f.RowPitch * y), f.Width);
        fclose(file);
        ++g_saved;
    }
    p.buffer->Unmap(0, &nothing);
}

void SavePictures(int frame)
{
    for (const Picture& p : g_waiting[frame])
        SavePicture(p);
    g_waiting[frame].clear();
}
