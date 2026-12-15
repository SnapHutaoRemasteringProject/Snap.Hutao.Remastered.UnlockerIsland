#include "CombineHotkey.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../Constants.h"
#include "HooksShared.h"

typedef Il2CppString* (*FindStringFn)(const char*);
typedef bool(*CraftEntryPartnerFn)(Il2CppString*, Il2CppString*, void*, void*, void*, const void*);
typedef void(*CraftEntryFn)(void*);
typedef bool(*CheckCanEnterFn)();

// Forward declarations for static helpers
static bool OpenCraftMenuCheck();
static bool DoOpenCraftMenu(bool check = false);

void CombineHotkey::Initialize()
{
    if (g_pEnv->Offsets.FindString)
    {
        findString = GetFunctionAddress(g_pEnv->Offsets.FindString);
    }

    if (g_pEnv->Offsets.CombineEntryPartner)
    {
        craftEntryPartner = GetFunctionAddress(g_pEnv->Offsets.CombineEntryPartner);
    }

    if (g_pEnv->Offsets.CombineEntry)
    {
        LPVOID craftEntryAddr = GetFunctionAddress(g_pEnv->Offsets.CombineEntry);
        if (craftEntryAddr)
        {
            MH_CreateHook(craftEntryAddr, &CombineHotkey::HookCraftEntry, &originalCraftEntry);
        }
    }

    if (g_pEnv->Offsets.CheckEnter)
    {
        checkCanEnter = GetFunctionAddress(g_pEnv->Offsets.CheckEnter);
    }

}

void CombineHotkey::OnUpdate()
{
    if (requestOpenCraft)
    {
        requestOpenCraft = false;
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
    if (!checkCanEnter)
        return false;

    CheckCanEnterFn checkCanEnterFunc = reinterpret_cast<CheckCanEnterFn>(checkCanEnter);
    return checkCanEnterFunc();
}

static bool DoOpenCraftMenu(bool check)
{
    if (check && !OpenCraftMenuCheck())
    {
        return false;
    }

    if (!findString || !craftEntryPartner)
    {
        return false;
    }

    FindStringFn findStringFunc = (FindStringFn)findString;
    CraftEntryPartnerFn craftEntryPartnerFunc = (CraftEntryPartnerFn)craftEntryPartner;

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

    if (originalCraftEntry)
    {
        CraftEntryFn original = (CraftEntryFn)originalCraftEntry;
        original(pThis);
    }
}
