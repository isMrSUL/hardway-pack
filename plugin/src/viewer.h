// Developer tool: F6 starts and stops a recording of all blood textures, one picture of each per second,
// into Plugins\bloodviewer\rec_<time>\. The format (.bv) is described in docs/file-formats.md.
#pragma once
#include "common.h"

void StartViewerHotkey();
bool StartPictures(LARGE_INTEGER now, LARGE_INTEGER perSecond);     // is it time for a new set of pictures?

// Records a copy of the texture. It must be a render target now; returns the state it is in afterwards.
D3D12_RESOURCE_STATES RecordPicture(ID3D12GraphicsCommandList* list, int frame, int index, ID3D12Resource* map, const D3D12_RESOURCE_DESC& desc);
void SavePictures(int frame);                                       // writes the files once the GPU is done
long PicturesSaved();
