// Falling drops (experimental, [Pass] Drops=1): drops leave the ends of wet streams, fall with real
// gravity and are drawn over the finished picture, hidden by whatever is in front of them.
#pragma once
#include "common.h"

bool InitDrops();
bool DropsReady();
bool IsDropsList(const ID3D12CommandList* list);

void ResetDropCounter(ID3D12GraphicsCommandList* list);     // once per tick, before SpawnDrops

struct DropSource
{
    D3D12_GPU_DESCRIPTOR_HANDLE table;      // drip map, position map, blood state, gravity map
    ID3D12Resource *drips, *positions, *blood, *gravity;
    UINT width, height;                     // of the blood texture
    float seconds;                          // since the last tick
    UINT tick;
};
void SpawnDrops(ID3D12GraphicsCommandList* list, const DropSource& source);

void DrawFallingDrops(IDXGISwapChain* swapChain);           // right before the picture is shown
void ReportDrops();
