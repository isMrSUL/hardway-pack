// Watches every texture the game creates, and makes the blood textures bigger on the way through.
#pragma once
#include "common.h"

bool InstallTextureHooks(ID3D12Device* device);   // false = the most important hook failed
void StartListingShapes();
void ReportTextureCounts();
void ReportShapes();

// The game paints new blood into 256x256 "working maps" first. Is this one of them?
bool IsWorkingBloodMap(ID3D12Resource* resource);

double SecondsSinceHooked();
