// Finds the depth buffer of the game's main view and keeps a copy of it, so that falling drops can hide
// behind things. Only used with [Pass] Drops=1.
#pragma once
#include "common.h"

void InstallSceneDepthHook(ID3D12Device* device);

void SceneDepthCandidate(SIZE_T depthHandle);                               // a wrestler is drawn with this depth buffer
void SceneDepthBound(ID3D12GraphicsCommandList* list, SIZE_T depthHandle);  // a command list draws with this depth buffer

ID3D12Resource* MainDepth();                                                // null until it is found
void NoteMainDepthState(D3D12_RESOURCE_STATES state);
bool DrewTheMainView(ID3D12CommandList* list);                              // answers yes once per filled list
void CopySceneDepth(ID3D12CommandQueue* queue);

ID3D12Resource* SceneDepthCopy();                                           // null until the first copy is made
long SceneDepthCopies();
