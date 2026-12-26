// The mod's own blood. About ten times a second, right after the game has sent its work to the GPU, this
// takes every wrestler's blood texture and lets the blood in it age, run down, drip, dry and re-bleed.
#pragma once
#include "common.h"

void InstallPassHooks(ID3D12Device* device);
void ReportPass();

CRITICAL_SECTION& PassLock();           // protects everything that records or submits our command lists
ID3D12CommandQueue* GameQueue();        // the game's main (DIRECT) queue, null until we have seen it work
bool IsOurCommandList(const ID3D12CommandList* list);
long CountPassError();
void ExecuteUnhooked(ID3D12CommandQueue* queue, UINT count, ID3D12CommandList* const* lists);
