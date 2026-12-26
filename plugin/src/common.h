// Things every part of the plugin needs: Windows + Direct3D 12 headers and a few tiny helpers.
#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

// Holds a CRITICAL_SECTION for as long as the variable lives.
struct ScopedLock
{
    explicit ScopedLock(CRITICAL_SECTION& lock) : m_lock(lock) { EnterCriticalSection(&m_lock); }
    ~ScopedLock() { LeaveCriticalSection(&m_lock); }
    ScopedLock(const ScopedLock&) = delete;
    ScopedLock& operator=(const ScopedLock&) = delete;
    CRITICAL_SECTION& m_lock;
};

template <typename T>
void SafeRelease(T*& object)
{
    if (object)
    {
        object->Release();
        object = nullptr;
    }
}

// "Log this only the first N times": returns the running number (1, 2, 3, ...).
inline long CountUp(volatile long& counter) { return InterlockedIncrement(&counter); }
