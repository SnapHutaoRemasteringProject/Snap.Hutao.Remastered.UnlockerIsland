#include "DisableCameraMove.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../runtime/RuntimeContext.h"

typedef bool(*EventCameraMoveFn)(void*, void*);

void DisableCameraMove::Initialize()
{
    if (g_runtime.eventCameraMoveAddress)
    {
        MH_CreateHook(g_runtime.eventCameraMoveAddress, &DisableCameraMove::HookEventCameraMove, &g_runtime.originalEventCameraMove);
    }
}

void* DisableCameraMove::GetHookFunction()
{
    return (void*)&DisableCameraMove::HookEventCameraMove;
}

bool DisableCameraMove::IsEnabled()
{
    return g_pEnv->DisableCameraMove != FALSE;
}

bool DisableCameraMove::HookEventCameraMove(void* pThis, void* event)
{
    if (g_pEnv->DisableCameraMove && !CheckResistInBeyd())
    {
        return true;
    }

    if (g_runtime.originalEventCameraMove)
    {
        EventCameraMoveFn original = (EventCameraMoveFn)g_runtime.originalEventCameraMove;
        return original(pThis, event);
    }
    return true;
}
