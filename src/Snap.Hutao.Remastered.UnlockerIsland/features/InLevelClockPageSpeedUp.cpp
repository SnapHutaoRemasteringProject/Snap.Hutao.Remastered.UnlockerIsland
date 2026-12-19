#include "InLevelClockPageSpeedUp.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "../Constants.h"
#include "../utils/Task.h"
#include "../runtime/RuntimeContext.h"

typedef void (*ButtonClickedFn)(void*);
typedef void (*ClosePageFn)(void*, const void*);
static ClosePageFn closeClockPage = nullptr;

void InLevelClockPageSpeedUp::Initialize()
{
    closeClockPage = reinterpret_cast<ClosePageFn>(g_runtime.inLevelClockPageClosePageFunction);
    if (g_runtime.inLevelClockPageOkButtonClickedAddress)
    {
        MH_CreateHook(g_runtime.inLevelClockPageOkButtonClickedAddress, &InLevelClockPageSpeedUp::HookInLevelClockPageOkButtonClicked, &g_runtime.originalInLevelClockPageOkButtonClicked);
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
    ButtonClickedFn original = (ButtonClickedFn)g_runtime.originalInLevelClockPageOkButtonClicked;

    if (g_pEnv->InLevelClockPageSpeedUp && closeClockPage && g_runtime.inLevelClockPageCloseButtonClicked)
    {
        if (original)
            original(pThis);

        Task::RunLater(100, [pThis]()
        {
            if (closeClockPage)
                closeClockPage(pThis, nullptr);
        });

        reinterpret_cast<ClosePageFn>(g_runtime.inLevelClockPageCloseButtonClicked)(pThis, nullptr);
        return;
    }

    if (original)
        original(pThis);
}
