#include "HidePlayerInfo.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Constants.h"
#include "../runtime/RuntimeContext.h"

typedef Il2CppString* (*FindStringFn)(const char*);
typedef void* (*FindGameObjectFn)(void*);
typedef void(*SetActiveFn)(void*, bool);
typedef void (*SetupPlayerProfilePageFn)(void*);

static void* FindObjectByPath(
    const char* path,
    FindStringFn findStringFunc,
    FindGameObjectFn findGameObjectFunc)
{
    Il2CppString* pathString = findStringFunc(path);
    return pathString ? findGameObjectFunc(pathString) : nullptr;
}

static void ForceHide(
    void* object,
    SetActiveFn setActiveFunc)
{
    if (!object)
    {
        return;
    }

    __try
    {
        setActiveFunc(object, false);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}

void HidePlayerInfo::Initialize()
{
    if (g_runtime.setupPlayerProfilePageAddress)
    {
        MH_CreateHook(g_runtime.setupPlayerProfilePageAddress, &HidePlayerInfo::HookSetupPlayerProfilePage, &g_runtime.originalSetupPlayerProfilePage);
    }
}

void HidePlayerInfo::OnUpdate()
{
    // UID hiding is event-driven from the SetWaterMaskUID hook; no polling.
}

void HidePlayerInfo::HideUidWatermark()
{
    if (!g_pEnv->HidePlayerInfo)
    {
        return;
    }

    if (!g_runtime.findString || !g_runtime.findGameObject || !g_runtime.setActive)
    {
        return;
    }

    FindStringFn findStringFunc = (FindStringFn)g_runtime.findString;
    FindGameObjectFn findGameObjectFunc = (FindGameObjectFn)g_runtime.findGameObject;
    SetActiveFn setActiveFunc = (SetActiveFn)g_runtime.setActive;

    void* uidObj = FindObjectByPath(UID_PATH, findStringFunc, findGameObjectFunc);
    ForceHide(uidObj, setActiveFunc);
}

void HidePlayerInfo::HideProfileInfo()
{
    if (!g_pEnv->HidePlayerInfo)
    {
        return;
    }

    if (!g_runtime.findString || !g_runtime.findGameObject || !g_runtime.setActive)
    {
        return;
    }

    FindStringFn findStringFunc = (FindStringFn)g_runtime.findString;
    FindGameObjectFn findGameObjectFunc = (FindGameObjectFn)g_runtime.findGameObject;
    SetActiveFn setActiveFunc = (SetActiveFn)g_runtime.setActive;

    const char* profilePaths[] = {
        PROFILE_UID_PATH,
        PROFILE_NAME_PATH,
        PROFILE_BIRTHDAY_PATH,
    };

    for (const char* path : profilePaths)
    {
        void* obj = FindObjectByPath(path, findStringFunc, findGameObjectFunc);
        ForceHide(obj, setActiveFunc);
    }
}

bool HidePlayerInfo::IsEnabled()
{
    return g_pEnv->HidePlayerInfo != FALSE;
}

void* HidePlayerInfo::GetHookFunction()
{
    return (void*)&HidePlayerInfo::HookSetupPlayerProfilePage;
}

void HidePlayerInfo::HookSetupPlayerProfilePage(void* pThis)
{
    if (g_runtime.originalSetupPlayerProfilePage)
    {
        SetupPlayerProfilePageFn original = (SetupPlayerProfilePageFn)g_runtime.originalSetupPlayerProfilePage;
        original(pThis);
    }

    // The page is allowed to open normally; hide the identity objects after
    // the original has populated them.
    if (g_pEnv->HidePlayerInfo)
    {
        HidePlayerInfo::HideProfileInfo();
    }
}
