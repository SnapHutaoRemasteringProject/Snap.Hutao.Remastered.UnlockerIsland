#include "HideGrass.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../Logger.h"
#include "../Constants.h"
#include "../runtime/RuntimeContext.h"

#include <string>

typedef void(*SetActiveFn)(void*, bool);
typedef Il2CppString* (*GetNameFn)(void*);

void HideGrass::Initialize()
{
    if (g_runtime.setActive)
    {
        MH_CreateHook(g_runtime.setActive, &HideGrass::HookSetActive, &g_runtime.originalSetActive);
    }
}

void* HideGrass::GetHookFunction()
{
    return (void*)&HideGrass::HookSetActive;
}

bool HideGrass::IsEnabled()
{
    return g_pEnv->HideGrass != FALSE;
}

void HideGrass::HookSetActive(void* pThis, bool active)
{
    if (g_pEnv->HideGrass && !CheckResistInBeyd() && active && g_runtime.getName)
    {
        GetNameFn getNameFunc = (GetNameFn)g_runtime.getName;
        Il2CppString* name = getNameFunc(pThis);
        if (name)
        {
            if (wcsstr(name->chars, L"_Grass_"))
            {
                for (std::wstring prefix : GrassPrefix)
                {
                    if (wcsstr(name->chars, prefix.c_str()))
                    {
                        Log(name);
                        return;
                    }
                }
            }
        }
    }

    SetActiveFn original = (SetActiveFn)g_runtime.originalSetActive;
    original(pThis, active);
}
