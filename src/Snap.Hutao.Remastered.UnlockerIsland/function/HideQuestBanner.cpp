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

    // CN 7.3: DGNHJEHGLBO.DDBPCHODLBD -> MonoInLevelMapPage._questBannerGroup.
    if (g_pEnv->HideQuestBanner && setActive)
    {
        if (g_pEnv->IsOversea)
        {
            if (void* banner = FindGameObject(QUEST_BANNER_PATH))
                reinterpret_cast<SetActiveFn>(setActive)(banner, false);
            return;
        }
        void* page = *reinterpret_cast<void**>(static_cast<unsigned char*>(pThis) + 0x2C0);
        if (!page)
            return;
        if (void* banner = *reinterpret_cast<void**>(static_cast<unsigned char*>(page) + 0xC8))
            ((SetActiveFn)setActive)(banner, false);
    }
}
