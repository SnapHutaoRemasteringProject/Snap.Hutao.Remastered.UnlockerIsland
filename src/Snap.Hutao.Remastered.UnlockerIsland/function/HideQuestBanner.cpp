#include "HideQuestBanner.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Constants.h"
#include "HooksShared.h"
#include "../utils/UnityUtils.h"

typedef void(*SetActiveFn)(void*, bool);
typedef void(*SetupQuestBannerFn)(void*);

void HideQuestBanner::Initialize()
{
    if (g_pEnv->Offsets.ObjectActive)
    {
        // Only resolve, SetActive hook is managed by HideGrass if needed
        if (!setActive)
        {
            setActive = GetFunctionAddress(g_pEnv->Offsets.ObjectActive);
        }
    }

    if (g_pEnv->Offsets.FindString && !findString)
        findString = GetFunctionAddress(g_pEnv->Offsets.FindString);

    if (g_pEnv->Offsets.FindObject)
        findGameObject = GetFunctionAddress(g_pEnv->Offsets.FindObject);

    if (g_pEnv->Offsets.QuestBanner)
    {
        LPVOID setupQuestBannerAddr = GetFunctionAddress(g_pEnv->Offsets.QuestBanner);
        if (setupQuestBannerAddr)
        {
            MH_CreateHook(setupQuestBannerAddr, &HideQuestBanner::HookSetupQuestBanner, &originalSetupQuestBanner);
        }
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
    if (originalSetupQuestBanner)
    {
        ((SetupQuestBannerFn)originalSetupQuestBanner)(pThis);
    }

    // Find the banner by its stable scene path so controller layouts/offsets
    // do not have to be tracked across client builds.
    if (g_pEnv->HideQuestBanner && setActive)
    {
        if (void* banner = FindGameObject(QUEST_BANNER_PATH))
            reinterpret_cast<SetActiveFn>(setActive)(banner, false);
    }
}
