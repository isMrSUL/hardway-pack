// Finds out what the game is doing: which of its shaders is running, and which textures hold the
// wrestlers' blood. Everything else in the plugin builds on these two answers.
#pragma once
#include "common.h"

// One line of hardway_shaders.txt. A compiled shader carries a 16-byte checksum of itself; comparing that
// checksum tells us which shader of hardway.cak a pipeline uses.
struct GameShader
{
    uint8_t digest[16];
    char name[32];              // "head 02_ps", "gear 05_ps", "mat 0_ps", "liquid 01_cs", ...
    bool isLiquid;              // one of the game's own blood painting shaders
    bool usesGravityMaps;       // patched to write the gravity, position and gear-blood data we need
    bool isGear;                // clothes: also needs a number per object
    volatile long pipelines;

    bool IsRingMat() const { return strncmp(name, "mat", 3) == 0; }
};

void InstallWatchHooks(ID3D12Device* device);
void ReportWatcher();

// ---- the wrestlers' blood textures: 512x512 for the head, 1024x512 for the body, times `scale`
bool LooksLikeWrestlerBlood(const D3D12_RESOURCE_DESC* desc, int scale);
void NoteWrestlerBlood(ID3D12Resource* resource, const D3D12_RESOURCE_DESC& desc);   // call for every new texture
bool IsWrestlerBlood(ID3D12Resource* resource);
int WrestlerOf(ID3D12Resource* resource);
int MatchOf(ID3D12Resource* resource);
int CurrentMatch();             // goes up when a new set of blood textures appears

void NoteWorkingMap();
void NoteCopyIntoBlood(ID3D12Resource* to, ID3D12Resource* from, const char* how);
