#include "InLevelClockPageSpeedUp.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "../Constants.h"
#include "../utils/Scanner.h"
#include "HooksShared.h"

typedef void (*ButtonClickedFn)(void*);
static ButtonClickedFn closeClockPage = nullptr;

void InLevelClockPageSpeedUp::Initialize()
{
    closeClockPage = reinterpret_cast<ButtonClickedFn>(Scanner::Scan(InLevelClockPageClosePagePattern));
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

    if (g_pEnv->InLevelClockPageSpeedUp && closeClockPage)
    {
        original(pThis);
        closeClockPage(pThis);
        return;
    }

    original(pThis);
}
