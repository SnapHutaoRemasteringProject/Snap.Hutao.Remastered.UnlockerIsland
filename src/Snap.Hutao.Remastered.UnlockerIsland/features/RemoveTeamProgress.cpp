#include "RemoveTeamProgress.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../runtime/RuntimeContext.h"

typedef bool(*CheckCanEnterFn)();
typedef void(*OpenTeamFn)();
using OpenTeamPageAccordinglyFn = void (*)(bool);
void RemoveTeamProgress::Initialize()
{
    if (g_runtime.openTeamAddress)
    {
        MH_CreateHook(g_runtime.openTeamAddress, &RemoveTeamProgress::HookOpenTeam, &g_runtime.originalOpenTeam);
    }
}

void* RemoveTeamProgress::GetHookFunction()
{
    return (void*)&RemoveTeamProgress::HookOpenTeam;
}

bool RemoveTeamProgress::IsEnabled()
{
    return g_pEnv->RemoveTeamProgress != FALSE;
}

void RemoveTeamProgress::HookOpenTeam()
{
    if (g_pEnv->RemoveTeamProgress && g_runtime.checkCanEnter && g_runtime.openTeamPageAccordingly && !CheckResistInBeyd())
    {
        CheckCanEnterFn checkCanEnterFunc = (CheckCanEnterFn)g_runtime.checkCanEnter;
        if (checkCanEnterFunc())
        {
            reinterpret_cast<OpenTeamPageAccordinglyFn>(g_runtime.openTeamPageAccordingly)(false);
            return;
        }
    }

    if (g_runtime.originalOpenTeam)
    {
        OpenTeamFn original = (OpenTeamFn)g_runtime.originalOpenTeam;
        original();
    }
}
