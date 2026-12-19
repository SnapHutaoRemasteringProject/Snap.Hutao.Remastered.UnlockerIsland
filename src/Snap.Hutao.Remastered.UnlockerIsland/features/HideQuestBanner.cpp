#include "HideQuestBanner.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Constants.h"
#include "../runtime/RuntimeContext.h"
#include "../utils/UnityUtils.h"

typedef void(*SetActiveFn)(void*, bool);
typedef void(*SetupQuestBannerFn)(void*);

void HideQuestBanner::Initialize()
{
    if (g_runtime.setupQuestBannerAddress)
    {
        MH_CreateHook(g_runtime.setupQuestBannerAddress, &HideQuestBanner::HookSetupQuestBanner, &g_runtime.originalSetupQuestBanner);
    }
}

void* HideQuestBanner::GetHookFunction()
{
    return (void*)&HideQuestBanner::HookSetupQuestBanner;
}

bool HideQuestBanner::IsEnabled()
{
    return g_pEnv->HideQuestBanner != FALSE;
}

void HideQuestBanner::HookSetupQuestBanner(void* pThis)
{
    if (g_runtime.originalSetupQuestBanner)
    {
        ((SetupQuestBannerFn)g_runtime.originalSetupQuestBanner)(pThis);
    }

    // Find the banner by its stable scene path so controller layouts/offsets
    // do not have to be tracked across client builds.
    if (g_pEnv->HideQuestBanner && g_runtime.setActive)
    {
        if (void* banner = FindGameObject(QUEST_BANNER_PATH))
            reinterpret_cast<SetActiveFn>(g_runtime.setActive)(banner, false);
    }
}
