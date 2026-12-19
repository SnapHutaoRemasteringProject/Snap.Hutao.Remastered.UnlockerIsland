#include "TouchMode.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "HooksShared.h"
#include "../utils/Scanner.h"

#include <cstdint>
#include <limits>

static char touchCallPatchBytes[5]{};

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

// The touch-screen button handler calls the device manager with
// `xor edx,edx; xor r8d,r8d; call SwitchDevice`.  Redirect that call through a
// small near stub so edx becomes 1 (KeyboardWithTouchScreen) while keeping the
// original third argument (false).  The stub is only active while TouchMode is
// enabled.
static Patch* CreateTouchAndKeyboardPatch(void* patternAddress)
{
    auto* callInstruction = static_cast<uint8_t*>(patternAddress) + 5;
    if (callInstruction[0] != 0xE8)
    {
        Log("[TouchMode] SwitchDevice call opcode not found");
        return nullptr;
    }

    void* switchDevice = Scanner::ResolveRelative(callInstruction);
    if (!switchDevice)
    {
        Log("[TouchMode] SwitchDevice target not resolved");
        return nullptr;
    }

    auto* stub = static_cast<uint8_t*>(AllocateNearGame(callInstruction, 32));
    if (!stub)
    {
        Log("[TouchMode] Failed to allocate near trampoline");
        return nullptr;
    }

    // mov edx, 1
    stub[0] = 0xBA;
    stub[1] = 0x01;
    stub[2] = 0x00;
    stub[3] = 0x00;
    stub[4] = 0x00;
    // xor r8d, r8d
    stub[5] = 0x45;
    stub[6] = 0x31;
    stub[7] = 0xC0;
    // jmp switchDevice
    const intptr_t jumpFrom = reinterpret_cast<intptr_t>(stub + 13);
    const intptr_t jumpTo = reinterpret_cast<intptr_t>(switchDevice);
    const int32_t jumpRel = static_cast<int32_t>(jumpTo - jumpFrom);
    stub[8] = 0xE9;
    memcpy(stub + 9, &jumpRel, sizeof(jumpRel));

    const intptr_t callFrom = reinterpret_cast<intptr_t>(callInstruction + 5);
    const intptr_t callTo = reinterpret_cast<intptr_t>(stub);
    const int32_t callRel = static_cast<int32_t>(callTo - callFrom);
    touchCallPatchBytes[0] = static_cast<char>(0xE8);
    memcpy(touchCallPatchBytes + 1, &callRel, sizeof(callRel));

    FlushInstructionCache(GetCurrentProcess(), stub, 13);
    return new Patch(callInstruction, touchCallPatchBytes, sizeof(touchCallPatchBytes));
}

void TouchMode::Initialize()
{
    if (g_pEnv->Offsets.TouchInput)
    {
        switchInputDeviceToTouchScreen = GetFunctionAddress(g_pEnv->Offsets.TouchInput);
    }
    if (g_pEnv->Offsets.KeyboardMouseInput)
    {
        switchInputDeviceToKeyboardMouse = GetFunctionAddress(g_pEnv->Offsets.KeyboardMouseInput);
    }

    if (switchInputDeviceToTouchScreen && touchAndKeyboardCallSite)
    {
        this->patch = CreateTouchAndKeyboardPatch(touchAndKeyboardCallSite);
        if (this->patch)
        {
            this->patch->SetIsPatched(g_pEnv->TouchMode != FALSE);
        }
    }
}

void TouchMode::OnUpdate()
{
    this->m_lastState = g_pEnv->TouchMode;
    if (this->patch)
    {
        this->patch->SetIsPatched(this->m_lastState != FALSE);
    }
    auto switchInput = this->m_lastState ? switchInputDeviceToTouchScreen : switchInputDeviceToKeyboardMouse;
    if (switchInput)
    {
        __try
        {
            reinterpret_cast<void(*)(void*)>(switchInput)(nullptr);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
    }
}

bool TouchMode::IsEnabled()
{
    return this->m_lastState != g_pEnv->TouchMode;
}
