#include "FastSkipTalk.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "HooksShared.h"
#include "../utils/MemoryUtils.h"
#include "../utils/Scanner.h"

#include <cstdint>
#include <cstring>
#include <limits>

typedef uint8_t(__fastcall* FastSkipTalkCheckFn)(void*);

struct FastSkipTalkCheckLayout
{
    uint32_t dialogOffset = 0;
    uint32_t talkRootOffset = 0;
    uint32_t flag1Offset = 0;
    uint32_t flag2Offset = 0;
    bool valid = false;
};

static char fastSkipTalkCallPatchBytes[5]{};
static FastSkipTalkCheckFn g_originalFastSkipTalkCheck = nullptr;
static const uint8_t* g_fastSkipTalkIFixFlag = nullptr;
static FastSkipTalkCheckLayout g_fastSkipTalkLayout{};

static void* AllocateNearGame(void* target, size_t size)
{
    SYSTEM_INFO info{};
    GetSystemInfo(&info);

    const uintptr_t granularity = info.dwAllocationGranularity ? info.dwAllocationGranularity : 0x10000;
    const uintptr_t center = reinterpret_cast<uintptr_t>(target) & ~(static_cast<uintptr_t>(granularity) - 1);
    constexpr uintptr_t maxDistance = 0x40000000ULL;

    for (uintptr_t delta = granularity; delta < maxDistance; delta += granularity)
    {
        uintptr_t candidates[2] = { center + delta, center - delta };
        for (uintptr_t candidate : candidates)
        {
            if (candidate < 0x10000 || candidate >= 0x00007FFFFFFF0000ULL)
                continue;

            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(reinterpret_cast<LPCVOID>(candidate), &mbi, sizeof(mbi)) == 0 || mbi.State != MEM_FREE)
                continue;

            void* memory = VirtualAlloc(reinterpret_cast<LPVOID>(candidate), size,
                MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (!memory)
                continue;

            const intptr_t diff = reinterpret_cast<uintptr_t>(memory) - reinterpret_cast<uintptr_t>(target);
            if (diff > static_cast<intptr_t>(INT32_MIN) && diff < static_cast<intptr_t>(INT32_MAX))
                return memory;

            VirtualFree(memory, 0, MEM_RELEASE);
        }
    }

    return nullptr;
}

static const uint8_t* ResolveIFixFlag(void* checkFunction)
{
    const auto* code = static_cast<const uint8_t*>(checkFunction);
    __try
    {
        // cmp byte ptr [rip+disp32], 1
        if (code[8] == 0x80 && code[9] == 0x3D && code[14] == 0x01)
        {
            return static_cast<const uint8_t*>(
                Scanner::ResolveRelative(const_cast<uint8_t*>(code + 8), 2, 7));
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return nullptr;
    }
    return nullptr;
}

static bool ParseFastSkipTalkLayout(void* checkFunction, FastSkipTalkCheckLayout& layout)
{
    const uint8_t* code = static_cast<const uint8_t*>(checkFunction);
    __try
    {
        // mov rax, [rsi+dialogOffset] (MonoTalkDialog)
        int i = 0;
        for (; i + 7 <= 0x40; ++i)
        {
            if (code[i] == 0x48 && code[i + 1] == 0x8B && code[i + 2] == 0x86)
                break;
        }
        if (i + 7 > 0x40)
            return false;

        uint32_t dialogOffset = 0;
        memcpy(&dialogOffset, code + i + 3, sizeof(dialogOffset));
        if (dialogOffset < 0x100 || dialogOffset > 0x1000)
            return false;

        // mov rcx, [rax+talkRootOffset] (talkRoot)
        int j = i + 7;
        for (; j + 7 <= 0x60; ++j)
        {
            if (code[j] == 0x48 && code[j + 1] == 0x8B && code[j + 2] == 0x88)
                break;
        }
        if (j + 7 > 0x60)
            return false;

        uint32_t talkRootOffset = 0;
        memcpy(&talkRootOffset, code + j + 3, sizeof(talkRootOffset));
        if (talkRootOffset > 0x200)
            return false;

        // cmp byte [rsi+flag1],0 ; jnz ... ; cmp byte [rsi+flag2],0 ; jz ...
        for (int k = j + 7; k + 18 <= 0x90; ++k)
        {
            if (code[k] != 0x80 || code[k + 1] != 0xBE || code[k + 6] != 0x00)
                continue;

            int branch1 = k + 7;
            int next = 0;
            if (code[branch1] == 0x75)
                next = branch1 + 2;
            else if (code[branch1] == 0x0F && code[branch1 + 1] == 0x85)
                next = branch1 + 6;
            else
                continue;

            if (next + 18 > 0x90 ||
                code[next] != 0x80 || code[next + 1] != 0xBE || code[next + 6] != 0x00)
            {
                continue;
            }

            int branch2 = next + 7;
            if (code[branch2] != 0x74 &&
                !(code[branch2] == 0x0F && code[branch2 + 1] == 0x84))
            {
                continue;
            }

            uint32_t flag1Offset = 0;
            uint32_t flag2Offset = 0;
            memcpy(&flag1Offset, code + k + 2, sizeof(flag1Offset));
            memcpy(&flag2Offset, code + next + 2, sizeof(flag2Offset));
            if (flag1Offset == 0 || flag1Offset > 0x2000 ||
                flag2Offset == 0 || flag2Offset > 0x2000)
            {
                continue;
            }

            layout.dialogOffset = dialogOffset;
            layout.talkRootOffset = talkRootOffset;
            layout.flag1Offset = flag1Offset;
            layout.flag2Offset = flag2Offset;
            layout.valid = true;
            return true;
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
    return false;
}

// Replacement for the second cooldown-check call in the 7.3 dialogue skip
// controller. The original returns false while Time <= cooldown; the 7.2
// feature NOPed the duplicated cooldown branch so the skip still runs while
// the talk dialog is active. Preserve the dialog/active/flag checks and only
// ignore the time comparison.
static uint8_t __fastcall FastSkipTalkCheckNoCooldown(void* child)
{
    if (!child || !g_originalFastSkipTalkCheck || !g_fastSkipTalkLayout.valid)
        return 0;

    if (g_originalFastSkipTalkCheck(child) != 0)
        return 1;

    // When the IFix wrapper path is active, the original result is authoritative.
    if (g_fastSkipTalkIFixFlag && *g_fastSkipTalkIFixFlag == 1)
        return 0;

    __try
    {
        auto* c = static_cast<uint8_t*>(child);
        void* dialog = *reinterpret_cast<void**>(c + g_fastSkipTalkLayout.dialogOffset);
        if (!dialog || *reinterpret_cast<void**>(static_cast<uint8_t*>(dialog) + 0x10) == nullptr)
            return 0;

        void* talkRoot = *reinterpret_cast<void**>(
            static_cast<uint8_t*>(dialog) + g_fastSkipTalkLayout.talkRootOffset);
        if (talkRoot && *reinterpret_cast<void**>(static_cast<uint8_t*>(talkRoot) + 0x10) != nullptr)
        {
            auto isActiveAddr = GetFunctionAddress(g_pEnv->Offsets.IsObjectActive);
            if (!isActiveAddr)
                return 0;

            typedef uint8_t(__fastcall* IsActiveFn)(void*);
            if (reinterpret_cast<IsActiveFn>(
                    reinterpret_cast<uintptr_t>(isActiveAddr))(talkRoot) == 0)
            {
                return 0;
            }
        }

        // (flag1 || !flag2) from the original check.
        if (*reinterpret_cast<uint8_t*>(c + g_fastSkipTalkLayout.flag1Offset) == 0 &&
            *reinterpret_cast<uint8_t*>(c + g_fastSkipTalkLayout.flag2Offset) != 0)
        {
            return 0;
        }

        return 1;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return 0;
    }
}

void FastSkipTalk::Initialize()
{
    DWORD offset = g_pEnv->Offsets.FastSkipTalk;
    if (!offset)
        return;

    auto* callSite = reinterpret_cast<uint8_t*>(
        reinterpret_cast<uintptr_t>(GetFunctionAddress(offset)));
    if (!callSite || callSite[0] != 0xE8)
        return;

    void* checkFunction = Scanner::ResolveRelative(callSite, 1, 5);
    if (!checkFunction)
    {
        Log("FastSkipTalk: check function target not resolved.");
        return;
    }

    g_originalFastSkipTalkCheck = reinterpret_cast<FastSkipTalkCheckFn>(
        reinterpret_cast<uintptr_t>(checkFunction));
    g_fastSkipTalkIFixFlag = ResolveIFixFlag(checkFunction);
    g_fastSkipTalkLayout = {};
    if (!ParseFastSkipTalkLayout(checkFunction, g_fastSkipTalkLayout))
    {
        Log("FastSkipTalk: check function layout not recognized - feature disabled.");
        return;
    }

    auto* stub = static_cast<uint8_t*>(AllocateNearGame(callSite, 32));
    if (!stub)
    {
        Log("FastSkipTalk: Failed to allocate near trampoline.");
        return;
    }

    // mov rax, &FastSkipTalkCheckNoCooldown ; jmp rax
    stub[0] = 0x48;
    stub[1] = 0xB8;
    const uint64_t target = reinterpret_cast<uintptr_t>(&FastSkipTalkCheckNoCooldown);
    memcpy(stub + 2, &target, sizeof(target));
    stub[10] = 0xFF;
    stub[11] = 0xE0;
    FlushInstructionCache(GetCurrentProcess(), stub, 12);

    const intptr_t callFrom = reinterpret_cast<intptr_t>(callSite + 5);
    const intptr_t callTo = reinterpret_cast<intptr_t>(stub);
    const int32_t callRel = static_cast<int32_t>(callTo - callFrom);
    fastSkipTalkCallPatchBytes[0] = static_cast<char>(0xE8);
    memcpy(fastSkipTalkCallPatchBytes + 1, &callRel, sizeof(callRel));

    this->patch = new Patch(callSite, fastSkipTalkCallPatchBytes, sizeof(fastSkipTalkCallPatchBytes));
    this->m_lastState = g_pEnv->FastSkipTalk != FALSE;
    this->patch->SetIsPatched(this->m_lastState);
    if (this->m_lastState)
        Log("FastSkipTalk: dialogue cooldown bypass applied.");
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
                Log("FastSkipTalk: dialogue cooldown bypass applied.");
            else
                Log("FastSkipTalk: dialogue cooldown bypass reverted.");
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
