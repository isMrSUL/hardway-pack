// HiRes: the blood textures are bigger than the game thinks (textures.cpp made them so). When the game
// draws into one of them, its drawing area has to grow by the same factor - and shrink back afterwards.
#pragma once
#include "common.h"

void InstallHiResHooks(ID3D12GraphicsCommandList* list);
void HiResTargetsBound(ID3D12GraphicsCommandList* list, bool bloodTextureIsBound);
