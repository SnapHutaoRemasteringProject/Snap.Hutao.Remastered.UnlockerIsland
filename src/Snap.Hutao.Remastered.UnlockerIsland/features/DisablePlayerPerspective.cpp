#include "DisablePlayerPerspective.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../Logger.h"
#include "../runtime/RuntimeContext.h"

typedef void (*PlayerPerspectiveFn)(void*, bool);

void DisablePlayerPerspective::Initialize()
{
    if (g_runtime.playerPerspectiveAddress)
    {
        MH_CreateHook(g_runtime.playerPerspectiveAddress, &DisablePlayerPerspective::HookPlayerPerspective, &g_runtime.originalPlayerPerspective);
    }
}

void DisablePlayerPerspective::OnUpdate()
{
}

void* DisablePlayerPerspective::GetHookFunction()
{
    return (void*)&DisablePlayerPerspective::HookPlayerPerspective;
}

bool DisablePlayerPerspective::IsEnabled()
{
    return g_pEnv->DisablePlayerPerspective != FALSE;
}

void DisablePlayerPerspective::HookPlayerPerspective(void* rcx, bool display)
{
    if (g_pEnv->DisablePlayerPerspective && !CheckResistInBeyd())
    {
        return;
    }

    if (g_runtime.originalPlayerPerspective)
    {
        PlayerPerspectiveFn original = (PlayerPerspectiveFn)g_runtime.originalPlayerPerspective;
        original(rcx, display);
    }
}
