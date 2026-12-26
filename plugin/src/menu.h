// The F4 menu, drawn with Dear ImGui over the finished picture.
#pragma once
#include "common.h"

void DrawMenuOver(IDXGISwapChain* swapChain, ID3D12Device* device, ID3D12CommandQueue* queue);
bool IsMenuList(const ID3D12CommandList* list);
