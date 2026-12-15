#include "ResinItem.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "HooksShared.h"
typedef void (*SetupResinListFn)(void*);

void ResinItem::Initialize()
{
    if (g_pEnv->Offsets.SetupResinList && g_pEnv->Offsets.ResinList)
    {
        LPVOID setupResinListAddr = GetFunctionAddress(g_pEnv->Offsets.SetupResinList);
        if (setupResinListAddr)
        {
            MH_CreateHook(setupResinListAddr, &ResinItem::HookSetupResinList, &originalSetupResinList);
        }
    }
}

void* ResinItem::GetHookFunction()
{
    return (void*)&ResinItem::HookSetupResinList;
}

bool ResinItem::IsEnabled()
{
    // Resin filtering is enabled if any resin item toggle is active
    return !g_pEnv->ResinItem000106 || !g_pEnv->ResinItem000201 ||
           !g_pEnv->ResinItem107009 || !g_pEnv->ResinItem107012 ||
           !g_pEnv->ResinItem220007;
}

void ResinItem::HookSetupResinList(void* pThis)
{
    SetupResinListFn original = reinterpret_cast<SetupResinListFn>(originalSetupResinList);
    original(pThis);

    // The caller initializes the reusable UI list after this method returns.
    // Preserve the backing array capacity and update the managed list size.
    Il2CppList<ULONG64>* resinList = *reinterpret_cast<Il2CppList<ULONG64>**>(
        static_cast<uint8_t*>(pThis) + g_pEnv->Offsets.ResinList);
    if (!resinList)
        return;

    resinList->RemoveAll([](ULONG64 item)
    {
        const UINT32 high = static_cast<UINT32>(item >> 32);
        const UINT32 low = static_cast<UINT32>(item);
        const auto matches = [=](UINT32 id) { return high == id || low == id; };
        return (matches(106) && !g_pEnv->ResinItem000106) ||
               (matches(201) && !g_pEnv->ResinItem000201) ||
               (matches(107009) && !g_pEnv->ResinItem107009) ||
               (matches(107012) && !g_pEnv->ResinItem107012) ||
               (matches(220007) && !g_pEnv->ResinItem220007);
    });
}
