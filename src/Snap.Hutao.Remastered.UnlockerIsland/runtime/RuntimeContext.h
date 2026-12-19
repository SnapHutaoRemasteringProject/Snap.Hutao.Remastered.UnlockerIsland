#pragma once

#include <Windows.h>
#include <cstdint>

#include "../framework.h"
#include "../utils/MemoryUtils.h"

// ============================================================
// RuntimeContext
//
// All game function pointers, hook target addresses, resolved
// field offsets and shared state are populated once in Hooks.cpp
// (after the offset table / pattern scan is resolved) and then
// consumed by IFeature implementations.
// ============================================================

typedef void (*CatherineEntryFn)(void* self);
typedef bool (*CatherineOpenDialogFn)(void* self, int32_t idx);
typedef void (*CatherineDialogCtorFn)(void* self, void* method);
typedef bool (*ExplorationEntryFn)(void* action, Il2CppString* text);
typedef Il2CppString* (*FindStringFn)(const char* text);
typedef void (*SetupPaimonConfigFn)(void* pThis);

struct RuntimeContext
{
    // --- Core utilities ---
    LPVOID findString = nullptr;
    LPVOID findGameObject = nullptr;
    LPVOID setActive = nullptr;
    LPVOID getActive = nullptr;
    LPVOID getName = nullptr;

    // --- Input device switching ---
    LPVOID switchInputDeviceToTouchScreen = nullptr;
    LPVOID switchInputDeviceToKeyboardMouse = nullptr;
    LPVOID switchInputDeviceToJoypad = nullptr;
    LPVOID touchAndKeyboardCallSite = nullptr;
    LPVOID inputHotSwitchPatchAddress = nullptr;

    // --- Craft / Combine ---
    LPVOID craftEntryPartner = nullptr;
    LPVOID checkCanOpenMap = nullptr;
    LPVOID craftEntryAddress = nullptr;

    // --- Team ---
    LPVOID checkCanEnter = nullptr;
    LPVOID openTeamPageAccordingly = nullptr;
    LPVOID openTeamAddress = nullptr;

    // --- Paimon display ---
    LPVOID avatarPaimonAppear = nullptr;
    LPVOID avatarPaimonDisappearAddress = nullptr;
    LPVOID originalAvatarPaimonDisappear = nullptr;

    // --- InLevelClockPage ---
    LPVOID inLevelClockPageCloseButtonClicked = nullptr;
    LPVOID inLevelClockPageClosePageFunction = nullptr;
    LPVOID inLevelClockPageOkButtonClickedAddress = nullptr;
    LPVOID originalInLevelClockPageOkButtonClicked = nullptr;

    // --- Hook target addresses (resolved centrally) ---
    LPVOID setupQuestBannerAddress = nullptr;
    LPVOID setupPlayerProfilePageAddress = nullptr;
    LPVOID eventCameraMoveAddress = nullptr;
    LPVOID showOneDamageTextExAddress = nullptr;
    LPVOID setupResinListAddress = nullptr;
    LPVOID getFrameCountAddress = nullptr;
    LPVOID playerPerspectiveAddress = nullptr;
    LPVOID checkCanOpenMapAddress = nullptr;
    LPVOID setupPaimonConfigAddress = nullptr;

    // --- Catherine redirect ---
    LPVOID catherineEntryAddress = nullptr;
    LPVOID catherineOpenDialog = nullptr;
    LPVOID catherineDialogCtorAddress = nullptr;
    LPVOID explorationPageEntry = nullptr;
    LPVOID originalCatherineEntry = nullptr;
    LPVOID originalCatherineDialogCtor = nullptr;

    // --- Special call sites ---
    LPVOID fastSkipTalkCallSite = nullptr;
    LPVOID playerDiveMosaicCallSite = nullptr;

    // --- Resolved data field offsets ---
    DWORD resinListFieldOffset = 0;
    DWORD uiEntryConfigStaticBlock = 0;
    DWORD uiEntryConfigStaticField = 0;
    DWORD uiEntryConfigEntryConfigs = 0;

    // --- State flags ---
    bool gameUpdateInit = false;
    bool isResistedLastFrame = false;
    bool requestOpenCraft = false;

    // --- Hook trampolines ---
    LPVOID originalGetFrameCount = nullptr;
    LPVOID originalSetFov = nullptr;
    LPVOID originalPlayerPerspective = nullptr;
    LPVOID originalPlayerDiveMosaic = nullptr;
    LPVOID originalSetupQuestBanner = nullptr;
    LPVOID originalEventCameraMove = nullptr;
    LPVOID originalShowOneDamageTextEx = nullptr;
    LPVOID originalCraftEntry = nullptr;
    LPVOID originalCheckCanOpenMap = nullptr;
    LPVOID originalOpenTeam = nullptr;
    LPVOID originalSetUID = nullptr;
    LPVOID originalSetActive = nullptr;
    LPVOID originalSetupResinList = nullptr;
    LPVOID originalGameUpdate = nullptr;
    LPVOID originalSetWaterMaskUID = nullptr;
    LPVOID originalSetupPlayerProfilePage = nullptr;
    LPVOID originalSetupPaimonConfig = nullptr;

    // --- Non-hooked call targets ---
    LPVOID setFrameCount = nullptr;
    LPVOID fnDisplayFog = nullptr;
};

extern RuntimeContext g_runtime;
