#include "hires.h"
#include "blood_pass.h"
#include "hooks.h"
#include "log.h"
#include "settings.h"

static void(STDMETHODCALLTYPE* Orig_RSSetViewports)(ID3D12GraphicsCommandList*, UINT, const D3D12_VIEWPORT*);
static void(STDMETHODCALLTYPE* Orig_RSSetScissorRects)(ID3D12GraphicsCommandList*, UINT, const D3D12_RECT*);

static const UINT kMaxAreas = 16;   // Direct3D 12 allows 16 viewports at once

// What this thread's command list has set, in the game's own (unscaled) numbers.
struct DrawingArea
{
    ID3D12GraphicsCommandList* list;
    bool scaled;                        // a big blood texture is bound right now
    UINT viewportCount, scissorCount;
    D3D12_VIEWPORT viewports[kMaxAreas];
    D3D12_RECT scissors[kMaxAreas];
};
static thread_local DrawingArea t_area;
static volatile long g_viewportsScaled, g_passesScaled;

static DrawingArea& AreaOf(ID3D12GraphicsCommandList* list)
{
    if (t_area.list != list)
    {
        t_area.list = list;
        t_area.scaled = false;
        t_area.viewportCount = t_area.scissorCount = 0;
    }
    return t_area;
}

static void ApplyViewports(const DrawingArea& area)
{
    if (!area.viewportCount)
        return;
    const float scale = area.scaled ? (float)g_settings.hiRes : 1.0f;
    D3D12_VIEWPORT v[kMaxAreas];
    for (UINT i = 0; i < area.viewportCount; ++i)
    {
        v[i] = area.viewports[i];
        v[i].TopLeftX *= scale;
        v[i].TopLeftY *= scale;
        v[i].Width *= scale;
        v[i].Height *= scale;
    }
    Orig_RSSetViewports(area.list, area.viewportCount, v);
}

static void ApplyScissors(const DrawingArea& area)
{
    if (!area.scissorCount)
        return;
    const LONG scale = area.scaled ? g_settings.hiRes : 1;
    D3D12_RECT r[kMaxAreas];
    for (UINT i = 0; i < area.scissorCount; ++i)
    {
        const D3D12_RECT& s = area.scissors[i];
        r[i] = { s.left * scale, s.top * scale, s.right * scale, s.bottom * scale };
    }
    Orig_RSSetScissorRects(area.list, area.scissorCount, r);
}

static void STDMETHODCALLTYPE Hook_RSSetViewports(ID3D12GraphicsCommandList* list, UINT count, const D3D12_VIEWPORT* viewports)
{
    DrawingArea& area = AreaOf(list);
    area.viewportCount = count < kMaxAreas ? count : kMaxAreas;
    for (UINT i = 0; i < area.viewportCount; ++i)
        area.viewports[i] = viewports[i];

    if (!area.scaled)
    {
        Orig_RSSetViewports(list, count, viewports);
        return;
    }
    ApplyViewports(area);
    if (CountUp(g_viewportsScaled) <= 4 && count)
        Log("HIRES: viewport %.0fx%.0f scaled x%d", viewports->Width, viewports->Height, g_settings.hiRes);
}

static void STDMETHODCALLTYPE Hook_RSSetScissorRects(ID3D12GraphicsCommandList* list, UINT count, const D3D12_RECT* rects)
{
    DrawingArea& area = AreaOf(list);
    area.scissorCount = count < kMaxAreas ? count : kMaxAreas;
    for (UINT i = 0; i < area.scissorCount; ++i)
        area.scissors[i] = rects[i];

    if (!area.scaled)
        Orig_RSSetScissorRects(list, count, rects);
    else
        ApplyScissors(area);
}

void HiResTargetsBound(ID3D12GraphicsCommandList* list, bool bloodTextureIsBound)
{
    if (g_settings.hiRes < 2 || !Orig_RSSetViewports || !Orig_RSSetScissorRects || IsOurCommandList(list))
        return;

    DrawingArea& area = AreaOf(list);
    if (area.scaled == bloodTextureIsBound)
        return;
    // The game often sets its viewport BEFORE it binds the texture, so set the remembered ones again.
    area.scaled = bloodTextureIsBound;
    ApplyViewports(area);
    ApplyScissors(area);
    if (area.scaled && CountUp(g_passesScaled) <= 6)
        Log("HIRES: a game pass binds a big blood map - viewport/scissor scaled x%d (vp %u, sc %u remembered)",
            g_settings.hiRes, area.viewportCount, area.scissorCount);
}

void InstallHiResHooks(ID3D12GraphicsCommandList* list)
{
    Hook(list, ListSlot::RSSetViewports, Hook_RSSetViewports, &Orig_RSSetViewports, "RSSetViewports");
    Hook(list, ListSlot::RSSetScissorRects, Hook_RSSetScissorRects, &Orig_RSSetScissorRects, "RSSetScissorRects");
}
