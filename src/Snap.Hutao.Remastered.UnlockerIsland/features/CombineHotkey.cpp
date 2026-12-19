#include "CombineHotkey.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../Constants.h"
#include "../runtime/RuntimeContext.h"

typedef Il2CppString* (*FindStringFn)(const char*);
typedef bool(*CraftEntryPartnerFn)(Il2CppString*, Il2CppString*, void*, void*, void*, const void*);
typedef void(*CraftEntryFn)(void*);
typedef bool(*CheckCanEnterFn)();

// Forward declarations for static helpers
static bool OpenCraftMenuCheck();
static bool DoOpenCraftMenu(bool check = false);

void CombineHotkey::Initialize()
{
    if (g_runtime.craftEntryAddress)
    {
        MH_CreateHook(g_runtime.craftEntryAddress, &CombineHotkey::HookCraftEntry, &g_runtime.originalCraftEntry);
    }
}

void CombineHotkey::OnUpdate()
{
    if (g_runtime.requestOpenCraft)
    {
        g_runtime.requestOpenCraft = false;
        DoOpenCraftMenu(true);
    }
}

void* CombineHotkey::GetHookFunction()
{
    return (void*)&CombineHotkey::HookCraftEntry;
}

bool CombineHotkey::IsEnabled()
{
    // The hotkey can request the synthesis page independently of redirection.
    return true;
}

static bool OpenCraftMenuCheck()
{
    // The map-source check requires a live context object.
    if (!g_runtime.checkCanEnter)
        return false;

    CheckCanEnterFn checkCanEnterFunc = reinterpret_cast<CheckCanEnterFn>(g_runtime.checkCanEnter);
    return checkCanEnterFunc();
}

static bool DoOpenCraftMenu(bool check)
{
    if (check && !OpenCraftMenuCheck())
    {
        return false;
    }

    if (!g_runtime.findString || !g_runtime.craftEntryPartner)
    {
        return false;
    }

    FindStringFn findStringFunc = (FindStringFn)g_runtime.findString;
    CraftEntryPartnerFn craftEntryPartnerFunc = (CraftEntryPartnerFn)g_runtime.craftEntryPartner;

    Il2CppString* strObj = findStringFunc(SYNTHESIS_PAGE_NAME);

    if (strObj)
        return craftEntryPartnerFunc(strObj, nullptr, nullptr, nullptr, nullptr, nullptr);

    return false;
}

void CombineHotkey::HookCraftEntry(void* pThis)
{
    if (g_pEnv->RedirectCombine && !CheckResistInBeyd() && DoOpenCraftMenu())
    {
        return;
    }

    if (g_runtime.originalCraftEntry)
    {
        CraftEntryFn original = (CraftEntryFn)g_runtime.originalCraftEntry;
        original(pThis);
    }
}
