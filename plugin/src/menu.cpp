#include "menu.h"
#include "log.h"
#include "settings.h"

#include "imgui.h"
#include "imgui_impl_dx12.h"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message, WPARAM w, LPARAM l);

static const int kFrames = 3;

static volatile long g_open;
static bool g_ready, g_broken, g_keyWasDown;
static bool g_filmAtStart;              // the film's pipelines are only made when it was on at the start
static char g_savedText[64];

static CRITICAL_SECTION g_lock;         // the window's messages arrive on another thread than Present
static HWND g_window;
static WNDPROC g_gameWindowProc;
static DXGI_FORMAT g_format;

static ID3D12DescriptorHeap *g_fontHeap, *g_targetHeap;
static ID3D12CommandAllocator* g_allocators[kFrames];
static ID3D12GraphicsCommandList* g_list;
static ID3D12Fence* g_fence;
static UINT64 g_fenceValues[kFrames], g_nextFence = 1;
static int g_frame;

bool IsMenuList(const ID3D12CommandList* list) { return list && list == g_list; }

// ------------------------------------------------------------------------------------- what is in the menu

static void Help(const char* text)
{
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", text);
}

static void Checkbox(const char* label, int& setting)
{
    bool on = setting != 0;
    if (ImGui::Checkbox(label, &on))
        setting = on;
}

static void BloodSection()
{
    Checkbox("Blood effects on", g_settings.passEnabled);
    Help("The Hardway mod's blood: growing streams, re-bleeding, drying. Off = the game's own blood only.");

    ImGui::BeginDisabled(!g_settings.passEnabled);
    Checkbox("Re-bleeding", g_settings.rebleed);
    Help("Cuts keep bleeding in pulses all match (every 18-32 s) - new streams each time.");

    ImGui::BeginDisabled(!g_filmAtStart && !g_settings.film);
    Checkbox("Running blood streams", g_settings.film);
    ImGui::EndDisabled();
    Help(g_filmAtStart ? "Blood runs down from the cut in thin streams."
                       : "Was off when the game started - turn it on, Save, and restart the game.");

    ImGui::SliderInt("Stream speed", &g_settings.filmSteps, 5, 40);
    Help("How fast the blood streams run down. 20 = normal.");
    ImGui::SliderInt("Drying time (s)", &g_settings.drySeconds, 30, 600);
    Help("How long fresh blood takes to dry fully. 150 = normal.");
    Checkbox("Drips", g_settings.flow);
    ImGui::SliderInt("Drip speed (%)", &g_settings.flowSpeedPercent, 25, 300);
    Checkbox("Real gravity (needs restart)", g_settings.gravity);
    Help("Blood runs the way gravity really pulls. Takes effect after Save + game restart.");
    ImGui::EndDisabled();
}

static void CakSection()
{
    ImGui::TextWrapped("These parts of the Hardway mod are built into hardway.cak. In this version they are shown here but can't be changed in game yet:");
    ImGui::BulletText("Sweat: 4 drops a lane, each trail dries after 5-10 s");
    ImGui::BulletText("Mat dirt: grows from clean to full over 5 minutes");
    ImGui::BulletText("Mat blood pools: slow spread (0.45x), smaller pools");
    ImGui::BulletText("Blood maps: %dx sharper", g_settings.hiRes);
}

static void DrawMenu()
{
    ImGui::SetNextWindowSize(ImVec2(460.0f * ImGui::GetIO().FontGlobalScale, 0.0f), ImGuiCond_Once);
    ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f), ImGuiCond_Once);
    bool open = true;
    if (ImGui::Begin("THE HARDWAY PACK", &open, ImGuiWindowFlags_NoCollapse))
    {
        ImGui::TextDisabled("F4 opens / closes this menu");
        ImGui::Separator();
        if (ImGui::CollapsingHeader("BLOOD  (changes right away)", ImGuiTreeNodeFlags_DefaultOpen))
            BloodSection();
        if (ImGui::CollapsingHeader("SWEAT, MAT DIRT, MAT POOLS"))
            CakSection();
        ImGui::Separator();
        if (ImGui::Button("Save"))
        {
            SaveMenuSettings();
            SYSTEMTIME now;
            GetLocalTime(&now);
            _snprintf_s(g_savedText, _TRUNCATE, "Saved to hardway.ini at %02d:%02d:%02d", now.wHour, now.wMinute, now.wSecond);
            Log("MENU: settings saved");
        }
        ImGui::SameLine();
        if (ImGui::Button("Close"))
            open = false;
        if (g_savedText[0])
        {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", g_savedText);
        }
    }
    ImGui::End();
    if (!open)
        g_open = 0;
}

static void SetStyle()
{
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    ImVec4* c = style.Colors;
    c[ImGuiCol_TitleBg] = ImVec4(0.30f, 0.04f, 0.04f, 1.0f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.45f, 0.05f, 0.05f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.90f, 0.20f, 0.20f, 1.0f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.80f, 0.15f, 0.15f, 1.0f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.25f, 0.25f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.40f, 0.06f, 0.06f, 0.9f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.60f, 0.12f, 0.12f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.40f, 0.06f, 0.06f, 0.8f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.55f, 0.10f, 0.10f, 0.8f);

    RECT area = {};
    GetClientRect(g_window, &area);
    const float scale = area.bottom - area.top > 1200 ? 1.5f : 1.0f;    // readable on 1440p and 4K
    style.ScaleAllSizes(scale);
    ImGui::GetIO().FontGlobalScale = scale;
}

// ------------------------------------------------------------------------------- getting it onto the screen

static LRESULT CALLBACK MenuWindowProc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    if (g_open && g_ready)
    {
        {
            ScopedLock lock(g_lock);
            ImGui_ImplWin32_WndProcHandler(window, message, w, l);
        }
        // While the menu is open, mouse and keyboard belong to it and the game must not react.
        const bool mouse = message >= WM_MOUSEFIRST && message <= WM_MOUSEHWHEEL;
        const bool keyboard = message >= WM_INPUT && message <= WM_UNICHAR;
        if (mouse || keyboard || message == WM_SETCURSOR)
            return message == WM_SETCURSOR;
    }
    return CallWindowProcA(g_gameWindowProc, window, message, w, l);
}

static bool InitMenu(IDXGISwapChain* swapChain, ID3D12Device* device, ID3D12CommandQueue* queue)
{
    DXGI_SWAP_CHAIN_DESC desc = {};
    if (FAILED(swapChain->GetDesc(&desc)) || !desc.OutputWindow)
    {
        Log("MENU: no window from the swap chain - menu off");
        return false;
    }
    g_window = desc.OutputWindow;
    g_format = desc.BufferDesc.Format;
    InitializeCriticalSection(&g_lock);

    const D3D12_DESCRIPTOR_HEAP_DESC fonts = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    const D3D12_DESCRIPTOR_HEAP_DESC targets = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    if (FAILED(device->CreateDescriptorHeap(&fonts, IID_PPV_ARGS(&g_fontHeap))) || FAILED(device->CreateDescriptorHeap(&targets, IID_PPV_ARGS(&g_targetHeap))))
        return false;
    for (auto& allocator : g_allocators)
        if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))))
            return false;
    if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocators[0], nullptr, IID_PPV_ARGS(&g_list))))
        return false;
    g_list->Close();
    if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence))))
        return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;       // do not leave imgui.ini / imgui_log.txt in the game folder
    ImGui::GetIO().LogFilename = nullptr;
    ImGui::StyleColorsDark();
    SetStyle();

    if (!ImGui_ImplWin32_Init(g_window))
    {
        Log("MENU: ImGui Win32 init failed");
        return false;
    }
    ImGui_ImplDX12_InitInfo init;
    init.Device = device;
    init.CommandQueue = queue;
    init.NumFramesInFlight = kFrames;
    init.RTVFormat = g_format;
    init.SrvDescriptorHeap = g_fontHeap;
    init.LegacySingleSrvCpuDescriptor = g_fontHeap->GetCPUDescriptorHandleForHeapStart();
    init.LegacySingleSrvGpuDescriptor = g_fontHeap->GetGPUDescriptorHandleForHeapStart();
    if (!ImGui_ImplDX12_Init(&init))
    {
        Log("MENU: ImGui DX12 init failed");
        return false;
    }

    g_gameWindowProc = (WNDPROC)SetWindowLongPtrA(g_window, GWLP_WNDPROC, (LONG_PTR)MenuWindowProc);
    g_filmAtStart = g_settings.film == 1;
    Log("MENU: ready (F4) - window %p, back buffer format %d", g_window, g_format);
    return true;
}

static void BackBufferBarrier(ID3D12Resource* backBuffer, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER b = {};
    b.Transition.pResource = backBuffer;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = before;
    b.Transition.StateAfter = after;
    g_list->ResourceBarrier(1, &b);
}

static void Render(ID3D12Resource* backBuffer, ID3D12Device* device, ID3D12CommandQueue* queue)
{
    const int frame = g_frame;
    if (g_fence->GetCompletedValue() < g_fenceValues[frame])
        return;                                 // the GPU is behind: no menu in this frame
    {
        ScopedLock lock(g_lock);
        ImGui::GetIO().MouseDrawCursor = true;
        ImGui_ImplDX12_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        DrawMenu();
        ImGui::Render();
    }

    const D3D12_CPU_DESCRIPTOR_HANDLE target = g_targetHeap->GetCPUDescriptorHandleForHeapStart();
    D3D12_RENDER_TARGET_VIEW_DESC view = {};
    view.Format = g_format;
    view.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    device->CreateRenderTargetView(backBuffer, &view, target);

    g_allocators[frame]->Reset();
    g_list->Reset(g_allocators[frame], nullptr);
    BackBufferBarrier(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    g_list->OMSetRenderTargets(1, &target, FALSE, nullptr);
    g_list->SetDescriptorHeaps(1, &g_fontHeap);
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), g_list);
    BackBufferBarrier(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    g_list->Close();

    ID3D12CommandList* lists[] = { g_list };
    queue->ExecuteCommandLists(1, lists);
    g_fenceValues[frame] = g_nextFence++;
    queue->Signal(g_fence, g_fenceValues[frame]);
    g_frame = (frame + 1) % kFrames;
}

void DrawMenuOver(IDXGISwapChain* swapChain, ID3D12Device* device, ID3D12CommandQueue* queue)
{
    if (g_broken || !swapChain || !device || !queue)
        return;

    const bool down = (GetAsyncKeyState(VK_F4) & 0x8000) != 0;
    if (down && !g_keyWasDown && (!g_window || GetForegroundWindow() == g_window))
    {
        g_open = !g_open;
        Log("MENU: F4 - %s", g_open ? "open" : "closed");
    }
    g_keyWasDown = down;
    if (!g_open)
        return;

    if (!g_ready)
    {
        if (!InitMenu(swapChain, device, queue))
        {
            g_broken = true;
            Log("MENU: could not start - menu off");
            return;
        }
        g_ready = true;
    }

    IDXGISwapChain3* chain = nullptr;
    if (FAILED(swapChain->QueryInterface(IID_PPV_ARGS(&chain))) || !chain)
        return;
    ID3D12Resource* backBuffer = nullptr;
    if (SUCCEEDED(chain->GetBuffer(chain->GetCurrentBackBufferIndex(), IID_PPV_ARGS(&backBuffer))) && backBuffer)
    {
        Render(backBuffer, device, queue);
        backBuffer->Release();
    }
    chain->Release();
}
