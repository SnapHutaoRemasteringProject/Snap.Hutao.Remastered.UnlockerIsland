#include "DisablePlayerDiveMosaic.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "HooksShared.h"

typedef void (*PlayerDiveMosaicFn)(void*, float);

static constexpr char playerDiveMosaicPatchBytes[] = "\xB8\x00\x00\x00\x00";

void DisablePlayerDiveMosaic::Initialize()
{
    if (g_pEnv->Offsets.PlayerDiveMosaic)
    {
        LPVOID playerDiveMosaicAddr = GetFunctionAddress(g_pEnv->Offsets.PlayerDiveMosaic);
        if (playerDiveMosaicAddr)
        {
            if (!IsCallOpcode((BYTE*)playerDiveMosaicAddr))
            {
                MH_CreateHook(playerDiveMosaicAddr, &DisablePlayerDiveMosaic::HookPlayerDiveMosaic, &originalPlayerDiveMosaic);
            }
            else
            {
                this->patch = new Patch(playerDiveMosaicAddr, playerDiveMosaicPatchBytes, 5);
                Log("DisablePlayerDiveMosaic: Patched PlayerDiveMosaic call.");
            }
        }
    }
}

void DisablePlayerDiveMosaic::OnUpdate()
{
    if (this->patch != nullptr)
    {
        this->patch->SetIsPatched(g_pEnv->DisablePlayerDiveMosaic);
    }
}

void* DisablePlayerDiveMosaic::GetHookFunction()
{
    return (void*)&DisablePlayerDiveMosaic::HookPlayerDiveMosaic;
}

bool DisablePlayerDiveMosaic::IsEnabled()
{
    // OnUpdate must also restore the patched call when the setting is disabled.
    return true;
}

void DisablePlayerDiveMosaic::HookPlayerDiveMosaic(void* a1, float a2)
{
    if (g_pEnv->DisablePlayerDiveMosaic)
    {
        return;
    }

    if (originalPlayerDiveMosaic)
    {
        PlayerDiveMosaicFn original = (PlayerDiveMosaicFn)originalPlayerDiveMosaic;
        original(a1, a2);
    }
}
