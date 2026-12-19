#pragma once

#include "../HookFunctionOffsets.h"
#include <Windows.h>

// Hardcoded offsets (used when game does not provide offsets via shared memory)
extern HookFunctionOffsets g_ChinaOffsets;
extern HookFunctionOffsets g_OverseaOffsets;

struct KnownGameBuild
{
    const char* Name;
    const char* Sha256;
    const HookFunctionOffsets* Offsets;
    DWORD TouchAndKeyboardCallSite;
    DWORD InputHotSwitch;
    DWORD ClosePageFunction;
};

// Returns the pre-scanned offset table when the running game executable's
// SHA-256 matches a known build; returns nullptr when pattern scanning is needed.
const KnownGameBuild* GetMatchedKnownBuild();
