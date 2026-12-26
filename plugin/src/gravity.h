// "Which way is down?" A blood texture is a flat, unfolded skin: down in the ring is a different direction
// at every pixel of it. The patched skin shaders in hardway.cak know the answer while they draw a wrestler,
// so they write it into extra maps made here:
//
//   gravity map   (256x128, one per blood texture)   .xy = down, in texture directions
//   position map  (256x128, one per blood texture)   .xyz = where this bit of skin is in the arena
//                                                    (the shaders of v1.0 do NOT fill it yet, so it stays empty)
//   gear hash     (one big table)                    blood by position, so that skin can stain the clothes
//                                                    next to it, and the other way round
//
// The shaders reach these maps through 129 descriptors that we place at the very end of the game's own
// descriptor heap, plus one descriptor table and one constant buffer that we set around the game's draws.
#pragma once
#include "common.h"
struct GameShader;

void InstallGravityListHooks(ID3D12GraphicsCommandList* list);
void InstallGravityDeviceHook(ID3D12Device* device);
bool InitGravity();                 // true once everything exists

// Around every draw of the game. Begin returns true if something was changed; then End must be called.
bool BeginGravityDraw(ID3D12GraphicsCommandList* list, const GameShader& shader, SIZE_T depthHandle, uint32_t meshNumber);
void EndGravityDraw(ID3D12GraphicsCommandList* list);

// ---- map slots 1-63, one per blood texture. Slot 0 is a spare that shaders may write to without harm.
static const int kMapSlots = 64;
int ClaimMapSlot();                 // 0 = none free
void FreeMapSlot(int slot);
ID3D12Resource* GravityMap(int slot);
ID3D12Resource* PositionMap(int slot);
bool TakeNeedsClearing(int slot);   // true once after a slot was handed out
bool MapsHaveSettled();             // a second after the start, when the shaders have filled them

// ---- the gear hash
static const UINT kGearHashBytes = 0x2080020;
ID3D12Resource* GearHash();
void NewMatch();                    // clothes start clean, the ring mat's dirt clock restarts
void TickGearHash(ID3D12GraphicsCommandList* list);

void NoteRingMatIndirect(bool gotOurTable);
void ReportGravityDraws();
void ReportGravity();
