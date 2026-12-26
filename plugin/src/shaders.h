// The mod's own shaders (plugin/shaders/*.hlsl). The build compiles them and turns each one into a byte
// array called g_<file>_<function>; SHADER(name) is what Direct3D wants to see.
#pragma once
#include "common.h"
#include "generated_shaders.h"

#define SHADER(name) D3D12_SHADER_BYTECODE{ g_##name, sizeof(g_##name) }
