#include "CatherineRedirect.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../Logger.h"
#include "../runtime/RuntimeContext.h"
#include "../utils/MemoryUtils.h"

#include <cstddef>

bool CatherineRedirect::s_redirecting = false;
void* CatherineRedirect::s_dialogSystem = nullptr;
uint32_t CatherineRedirect::s_callCount = 0;

void CatherineRedirect::Initialize()
{
    const bool sharedEntry = g_runtime.catherineEntryAddress &&
        g_runtime.catherineEntryAddress == g_runtime.catherineOpenDialog;
    if (g_runtime.catherineEntryAddress)
    {
        if (sharedEntry)
        {
            MH_CreateHook(g_runtime.catherineEntryAddress, &CatherineRedirect::HookDailyDialog, &g_runtime.originalCatherineEntry);
        }
        else
        {
            MH_CreateHook(g_runtime.catherineEntryAddress, &CatherineRedirect::HookCatherineEntry, &g_runtime.originalCatherineEntry);
        }
    }

    if (g_runtime.catherineDialogCtorAddress && !sharedEntry)
    {
        MH_CreateHook(g_runtime.catherineDialogCtorAddress, &CatherineRedirect::HookDialogCtor, &g_runtime.originalCatherineDialogCtor);
    }
}

bool CatherineRedirect::HookDailyDialog(void* self, int32_t index, const void* method)
{
    using DailyDialogFn = bool (*)(void*, int32_t, const void*);
    auto original = reinterpret_cast<DailyDialogFn>(g_runtime.originalCatherineEntry);
    if (!original)
        return false;

    if (IsRedirectEnabled() && !s_redirecting && !CheckResistInBeyd() &&
        ((++s_callCount) & 1u))
    {
        s_redirecting = true;
        const bool opened = OpenExplorationPage();
        s_redirecting = false;
        if (opened)
            return false;
    }
    return original(self, index, method);
}



void* CatherineRedirect::GetHookFunction()
{
    return (void*)&CatherineRedirect::HookCatherineEntry;
}

bool CatherineRedirect::IsEnabled()
{
    return IsRedirectEnabled();
}

bool CatherineRedirect::IsRedirectEnabled()
{
    if (g_pEnv == nullptr)
    {
        return false;
    }

    return g_pEnv->RedirectCatherine != FALSE;
}


bool CatherineRedirect::OpenDialog()
{
    if (s_dialogSystem == nullptr)
    {
        Log("CatherineRedirect: dialog system not captured yet - falling back to the original flow");
        return false;
    }

    if (g_runtime.catherineOpenDialog == nullptr)
    {
        return false;
    }

    const int32_t idx = 0;

    __try
    {
        ((CatherineOpenDialogFn)g_runtime.catherineOpenDialog)(s_dialogSystem, idx);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
    return true;
}

bool CatherineRedirect::OpenExplorationPage()
{
    if (g_runtime.explorationPageEntry == nullptr)
    {
        return false;
    }

    if (g_runtime.findString == nullptr)
    {
        return false;
    }

    Il2CppString* pageId = ((FindStringFn)g_runtime.findString)(EXPLORATION_PAGE_ID);
    if (pageId == nullptr)
    {
        return false;
    }

    bool opened = false;

    __try
    {
        opened = ((ExplorationEntryFn)g_runtime.explorationPageEntry)(nullptr, pageId);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }

    return opened;
}

void CatherineRedirect::HookCatherineEntry(void* self)
{
    const bool odd = ((++s_callCount) & 1u) != 0u;
    bool handled = false;

    if (IsRedirectEnabled() && !s_redirecting && !CheckResistInBeyd())
    {
        s_redirecting = true;
        handled = odd ? OpenExplorationPage() : OpenDialog();
        s_redirecting = false;
    }


    if (!handled && g_runtime.originalCatherineEntry != nullptr)
    {
        ((CatherineEntryFn)g_runtime.originalCatherineEntry)(self);
    }
}

void CatherineRedirect::HookDialogCtor(void* self, void* method)
{
    if (self != nullptr && s_dialogSystem == nullptr)
    {
        s_dialogSystem = self;
        Logf("CatherineRedirect: dialog system captured from ctor (%p)", self);
    }

    if (g_runtime.originalCatherineDialogCtor != nullptr)
    {
        ((CatherineDialogCtorFn)g_runtime.originalCatherineDialogCtor)(self, method);
    }
}
