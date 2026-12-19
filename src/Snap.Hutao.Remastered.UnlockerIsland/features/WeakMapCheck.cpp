#include "WeakMapCheck.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../runtime/RuntimeContext.h"

typedef bool(*CheckCanOpenMapFn)(void*);

void WeakMapCheck::Initialize()
{
    if (g_runtime.checkCanOpenMapAddress)
    {
        MH_CreateHook(g_runtime.checkCanOpenMapAddress, &WeakMapCheck::HookCheckCanOpenMap, &g_runtime.originalCheckCanOpenMap);
    }
}

void* WeakMapCheck::GetHookFunction()
{
    return (void*)&WeakMapCheck::HookCheckCanOpenMap;
}

bool WeakMapCheck::IsEnabled()
{
    return g_pEnv->WeakMapCheck != FALSE;
}

bool WeakMapCheck::HookCheckCanOpenMap(void* pThis)
{
    if (g_pEnv->WeakMapCheck)
    {
        return false;
    }

    CheckCanOpenMapFn original = (CheckCanOpenMapFn)g_runtime.originalCheckCanOpenMap;
    return original(pThis);
}
