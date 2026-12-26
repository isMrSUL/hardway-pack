// Built instead of menu.cpp when CMake runs with -DHARDWAY_MENU=OFF (no Dear ImGui needed).
#include "menu.h"

void DrawMenuOver(IDXGISwapChain*, ID3D12Device*, ID3D12CommandQueue*) {}
bool IsMenuList(const ID3D12CommandList*) { return false; }
