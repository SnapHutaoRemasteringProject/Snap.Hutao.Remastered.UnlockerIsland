#include "FastSkipTalk.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "HooksShared.h"

static constexpr char fastSkipTalkPatchBytes[] = "\x90\x90\x90\x90\x90\x90";

void FastSkipTalk::Initialize()
{
    DWORD offset = g_pEnv->Offsets.FastSkipTalk;

    if (offset)
    {
        LPVOID addr = GetFunctionAddress(offset);
        if (addr)
        {
            // A short JBE is two bytes; a near JBE is six.
            const unsigned char* code = static_cast<const unsigned char*>(addr);
            const size_t size = code[0] == 0x76 ? 2 : 6;
            this->patch = new Patch(addr, fastSkipTalkPatchBytes, size);
            this->m_lastState = g_pEnv->FastSkipTalk != FALSE;
            this->patch->SetIsPatched(this->m_lastState);
            if (this->m_lastState)
                Log("FastSkipTalk: dialogue cooldown NOP applied.");
        }
    }
}

void FastSkipTalk::OnUpdate()
{
    if (this->patch)
    {
        bool enabled = g_pEnv->FastSkipTalk != FALSE;
        if (enabled != this->m_lastState)
        {
            this->m_lastState = enabled;
            this->patch->SetIsPatched(enabled);
            if (enabled)
                Log("FastSkipTalk: dialogue cooldown NOP applied.");
            else
                Log("FastSkipTalk: dialogue cooldown NOP reverted.");
        }
    }
}

void* FastSkipTalk::GetHookFunction()
{
    return nullptr;
}

bool FastSkipTalk::IsEnabled()
{
    // OnUpdate also restores the patch when the setting is turned off.
    return true;
}
