#include "CoreHooks.h"
#include "FeatureRegistry.h"
#include "HookWndProc.h"

#include "../BeyondResist.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "../features/HidePlayerInfo.h"
#include "../runtime/RuntimeContext.h"
#include "../utils/Task.h"

typedef void (*SetFovFn)(void*, float);
typedef void (*UpdateFn)(void*);
typedef void (*SetUidFn)(void*, uint32_t);
typedef void (*SetWaterMaskUIDFn)(void*, Il2CppString*, bool);

void MasterHookSetFov(void* a1, float changeFovValue)
{
    if (!g_runtime.gameUpdateInit)
    {
        g_runtime.gameUpdateInit = true;
    }

    DispatchFeatureUpdate();

    // FOV override (must be done here because it modifies the parameter)
    if (changeFovValue > 30.0f && g_pEnv->EnableSetFov && !CheckResistInBeyd())
    {
        changeFovValue = g_pEnv->FieldOfView;
    }

    if (g_runtime.originalSetFov)
    {
        SetFovFn original = (SetFovFn)g_runtime.originalSetFov;
        original(a1, changeFovValue);
    }
}

void HookGameUpdate(void* pThis)
{
    g_runtime.isResistedLastFrame = CheckResistInBeyd();

    if (!GetUnityMainWindow())
    {
        InitializeWndProcHooks();
    }

    Task::Tick();

    if (g_runtime.originalGameUpdate)
    {
        UpdateFn original = (UpdateFn)g_runtime.originalGameUpdate;
        original(pThis);
    }
}

void HookSetUID(void* pThis, uint32_t uid)
{
    g_pEnv->Uid = uid;

    if (g_runtime.originalSetUID)
    {
        SetUidFn original = (SetUidFn)g_runtime.originalSetUID;
        original(pThis, uid);
    }
}

void HookSetWaterMaskUID(void* pThis, Il2CppString* text, bool flag)
{
    // Run even when text is null: exiting 千星奇域 may clear the watermark
    // UID (null), which must also lift the resist state.
    CacheResistState(text);

    if (g_runtime.originalSetWaterMaskUID)
    {
        SetWaterMaskUIDFn original = (SetWaterMaskUIDFn)g_runtime.originalSetWaterMaskUID;
        original(pThis, text, flag);
    }

    // Hide the watermark UID object after it has been (re)set.
    HidePlayerInfo::HideUidWatermark();
}

void RequestOpenCraft()
{
    g_runtime.requestOpenCraft = true;
}
