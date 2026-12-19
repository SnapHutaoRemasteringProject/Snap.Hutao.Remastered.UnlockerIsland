#include "DisableFog.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../runtime/RuntimeContext.h"

typedef void(*SetEnableFogRenderingFn)(bool);

void DisableFog::Initialize()
{
}

void DisableFog::OnUpdate()
{
    if (g_runtime.fnDisplayFog)
    {
        SetEnableFogRenderingFn setFog = (SetEnableFogRenderingFn)g_runtime.fnDisplayFog;
        setFog(!g_pEnv->DisableFog);
    }
}

bool DisableFog::IsEnabled()
{
    return g_pEnv->DisableFog != FALSE;
}
