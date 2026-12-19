#include "InLevelClockPageSpeedUp.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "../Constants.h"
#include "../utils/Task.h"
#include "HooksShared.h"

typedef void (*ButtonClickedFn)(void*);
typedef void (*ClosePageFn)(void*, const void*);
static ClosePageFn closeClockPage = nullptr;

void InLevelClockPageSpeedUp::Initialize()
{
    closeClockPage = reinterpret_cast<ClosePageFn>(inLevelClockPageClosePageFunction);
    if (g_pEnv->Offsets.InLevelClockPageOkButtonClicked)
    {
        LPVOID inLevelClockPageOkButtonClickedAddr = GetFunctionAddress(g_pEnv->Offsets.InLevelClockPageOkButtonClicked);
        if (inLevelClockPageOkButtonClickedAddr)
        {
            MH_CreateHook(inLevelClockPageOkButtonClickedAddr, &InLevelClockPageSpeedUp::HookInLevelClockPageOkButtonClicked, &originalInLevelClockPageOkButtonClicked);
        }
    }

    if (g_pEnv->Offsets.InLevelClockPageCloseButtonClicked)
    {
        inLevelClockPageCloseButtonClicked = GetFunctionAddress(g_pEnv->Offsets.InLevelClockPageCloseButtonClicked);
    }
}

void* InLevelClockPageSpeedUp::GetHookFunction()
{
    return (void*)&InLevelClockPageSpeedUp::HookInLevelClockPageOkButtonClicked;
}

bool InLevelClockPageSpeedUp::IsEnabled()
{
    return g_pEnv->InLevelClockPageSpeedUp != FALSE;
}

void InLevelClockPageSpeedUp::HookInLevelClockPageOkButtonClicked(void* pThis)
{
    ButtonClickedFn original = (ButtonClickedFn)originalInLevelClockPageOkButtonClicked;

    if (g_pEnv->InLevelClockPageSpeedUp && closeClockPage && inLevelClockPageCloseButtonClicked)
    {
        if (original)
            original(pThis);

        Task::RunLater(100, [pThis]()
        {
            if (closeClockPage)
                closeClockPage(pThis, nullptr);
        });

        reinterpret_cast<ClosePageFn>(inLevelClockPageCloseButtonClicked)(pThis, nullptr);
        return;
    }

    if (original)
        original(pThis);
}
