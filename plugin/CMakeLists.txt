cmake_minimum_required(VERSION 3.20)
project(hardway LANGUAGES CXX)

option(HARDWAY_MENU "Build the F4 menu (needs Dear ImGui 1.91.9b in third_party/imgui)" ON)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "The game is a 64-bit Windows program, so the plugin must be too. Use the x64 compiler.")
endif()

# ---------------------------------------------------------------- shaders: HLSL -> bytes inside the plugin

# dxc.exe comes with the Windows SDK. Pass -DDXC=<path> if it is not found.
file(GLOB SDK_BINS "C:/Program Files (x86)/Windows Kits/10/bin/10.*/x64")
list(SORT SDK_BINS COMPARE NATURAL ORDER DESCENDING)
find_program(DXC dxc HINTS ${SDK_BINS} REQUIRED)
message(STATUS "Shader compiler: ${DXC}")

set(GENERATED "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${GENERATED}")
set(SHADER_HEADERS "")
set(SHADER_INCLUDES "// Made by CMake. Do not edit.\n#pragma once\n")

# add_shader(<array name> <file> <function> <vs_6_0|ps_6_0|cs_6_0> [more dxc options])
function(add_shader name file entry profile)
    set(header "${GENERATED}/${name}.h")
    add_custom_command(OUTPUT "${header}"
        COMMAND "${DXC}" -nologo -T ${profile} -E ${entry} -O3 ${ARGN} -Vn g_${name} -Fh "${header}" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${file}"
        DEPENDS "shaders/${file}" "shaders/common.hlsli"
        COMMENT "Shader ${name}" VERBATIM)
    set(SHADER_HEADERS ${SHADER_HEADERS} "${header}" PARENT_SCOPE)
    set(SHADER_INCLUDES "${SHADER_INCLUDES}#include \"${name}.h\"\n" PARENT_SCOPE)
endfunction()

add_shader(blood_pass_vs  blood_pass.hlsl vs  vs_6_0)
add_shader(blood_pass_psA blood_pass.hlsl psA ps_6_0)
add_shader(blood_pass_psF blood_pass.hlsl psF ps_6_0)
add_shader(blood_pass_psB blood_pass.hlsl psB ps_6_0)
foreach(step csLap csFlux csUpdate csNeck csBleed csStainDry csSeam)
    add_shader(film_full_${step} film.hlsl ${step} cs_6_0 -DFILM_SCALE=1)
    add_shader(film_half_${step} film.hlsl ${step} cs_6_0 -DFILM_SCALE=2)
endforeach()
foreach(step csStamp csGen csMark)
    add_shader(gear_hash_${step} gear_hash.hlsl ${step} cs_6_0)
endforeach()
foreach(step csReset csSpawn csUpdate)
    add_shader(drops_${step} drops.hlsl ${step} cs_6_0)
endforeach()
add_shader(drops_vsDrop drops.hlsl vsDrop vs_6_0)
add_shader(drops_psDrop drops.hlsl psDrop ps_6_0)
file(CONFIGURE OUTPUT "${GENERATED}/generated_shaders.h" CONTENT "${SHADER_INCLUDES}")

# ------------------------------------------------------------------------------------------- the plugin

add_library(hardway SHARED
    src/dllmain.cpp src/log.cpp src/settings.cpp src/hooks.cpp src/gpu.cpp
    src/textures.cpp src/capture.cpp src/hires.cpp src/watcher.cpp
    src/gravity.cpp src/scene_depth.cpp src/blood_pass.cpp src/drops.cpp src/viewer.cpp
    ${SHADER_HEADERS})

set_target_properties(hardway PROPERTIES PREFIX "" SUFFIX ".asi"
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # no Visual C++ runtime to install
target_include_directories(hardway PRIVATE src "${GENERATED}")
target_link_libraries(hardway PRIVATE d3d12 dxgi dxguid user32)
if(MSVC)
    target_compile_options(hardway PRIVATE /W4 /permissive- /utf-8)
endif()

if(HARDWAY_MENU)
    set(IMGUI "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
    if(NOT EXISTS "${IMGUI}/imgui.cpp")
        message(FATAL_ERROR "Dear ImGui is missing. Put version 1.91.9b into plugin/third_party/imgui "
            "(see plugin/third_party/README.md), or build without the menu: -DHARDWAY_MENU=OFF")
    endif()
    add_library(imgui STATIC
        "${IMGUI}/imgui.cpp" "${IMGUI}/imgui_draw.cpp" "${IMGUI}/imgui_tables.cpp" "${IMGUI}/imgui_widgets.cpp"
        "${IMGUI}/backends/imgui_impl_dx12.cpp" "${IMGUI}/backends/imgui_impl_win32.cpp")
    target_include_directories(imgui PUBLIC "${IMGUI}" "${IMGUI}/backends")
    set_target_properties(imgui PROPERTIES CXX_STANDARD 17 MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_sources(hardway PRIVATE src/menu.cpp)
    target_link_libraries(hardway PRIVATE imgui d3dcompiler)
else()
    target_sources(hardway PRIVATE src/menu_off.cpp)
endif()
