#include "LegacyPaimonMenu.h"

#include "../dllmain.h"
#include "../framework.h"
#include "../il2cpp/MoleMole/PaimonEntryConfig.h"
#include "../Logger.h"
#include "../utils/MemoryUtils.h"
#include "../runtime/RuntimeContext.h"

#include <cstddef>
#include <cstdint>

// ============================================================
// IFeature
// ============================================================

void LegacyPaimonMenu::Initialize()
{
    if (g_runtime.setupPaimonConfigAddress)
    {
        MH_CreateHook(g_runtime.setupPaimonConfigAddress, &LegacyPaimonMenu::HookSetupPaimonConfig,
            &g_runtime.originalSetupPaimonConfig);
    }
}

void* LegacyPaimonMenu::GetHookFunction()
{
    return (void*)&LegacyPaimonMenu::HookSetupPaimonConfig;
}

bool LegacyPaimonMenu::IsEnabled()
{
    return g_pEnv->LegacyPaimonMenu != FALSE;
}

void LegacyPaimonMenu::HookSetupPaimonConfig(void* pThis)
{
    ApplyPatches();

    if (g_runtime.originalSetupPaimonConfig != nullptr)
    {
        ((SetupPaimonConfigFn)g_runtime.originalSetupPaimonConfig)(pThis);
    }
}

// ============================================================
// UIEntryConfig 补丁规则
// ============================================================

const char* LegacyPaimonMenu::EntryTypeName(MoleMole::PaimonEntryType type)
{
    switch (type)
    {
    case MoleMole::PaimonEntryType::BeyondMall:
        return "BeyondMall";
    case MoleMole::PaimonEntryType::BeyondRecommended:
        return "BeyondRecommended";
    default:
        return "unknown";
    }
}

bool LegacyPaimonMenu::ShouldShowInBeyondOnly(MoleMole::PaimonEntryType type)
{
    return type == MoleMole::PaimonEntryType::BeyondMall ||
        type == MoleMole::PaimonEntryType::BeyondRecommended;
}

// ============================================================
// 补丁
// ============================================================

void LegacyPaimonMenu::PatchEntryConfigs(void* listPointer)
{
    auto* list = (Il2CppList<MoleMole::PaimonEntryConfig>*)listPointer;
    const int count = list->Count();

    for (int i = 0; i < count; ++i)
    {
        MoleMole::PaimonEntryConfig entry = list->Get(i);
        if (!ShouldShowInBeyondOnly(entry.entryType))
        {
            continue;
        }

        Logf("LegacyPaimonMenu: entryType=%d (%s), "
            "teyvatList %d -> %d",
            (int)entry.entryType, EntryTypeName(entry.entryType),
            (int)entry.teyvatList, (int)MoleMole::PaimonTeyvatListType::UGCFold);

        entry.teyvatList = MoleMole::PaimonTeyvatListType::UGCFold;
        list->Set(i, entry);
    }
}

void LegacyPaimonMenu::UnpatchEntryConfigs(void* listPointer)
{
    auto* list = (Il2CppList<MoleMole::PaimonEntryConfig>*)listPointer;
    const int count = list->Count();

    for (int i = 0; i < count; ++i)
    {
        MoleMole::PaimonEntryConfig entry = list->Get(i);
        if (!ShouldShowInBeyondOnly(entry.entryType))
        {
            continue;
        }

        Logf("LegacyPaimonMenu: entryType=%d (%s), "
            "teyvatList %d -> %d",
            (int)entry.entryType, EntryTypeName(entry.entryType),
            (int)entry.teyvatList, (int)MoleMole::PaimonTeyvatListType::Main);

        entry.teyvatList = MoleMole::PaimonTeyvatListType::Main;
        list->Set(i, entry);
    }
}

void* LegacyPaimonMenu::ResolveUIEntryConfig()
{
    void* staticBlock = *(void**)((uint8_t*)g_hModule + g_runtime.uiEntryConfigStaticBlock);
    return *(void**)((uint8_t*)staticBlock + g_runtime.uiEntryConfigStaticField);
}

void LegacyPaimonMenu::PatchEntryConfigsIfReady()
{
    void* config = ResolveUIEntryConfig();
    void* listPointer = *(void**)((uint8_t*)config + g_runtime.uiEntryConfigEntryConfigs);

    if (g_pEnv->LegacyPaimonMenu)
    {
		PatchEntryConfigs(listPointer);
	}
	else
	{
		UnpatchEntryConfigs(listPointer);
    }
}

void LegacyPaimonMenu::ApplyPatches()
{
    __try
    {
        PatchEntryConfigsIfReady();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Log("LegacyPaimonMenu: patch failed");
    }
}
