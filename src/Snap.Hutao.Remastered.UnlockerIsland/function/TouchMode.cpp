#include "TouchMode.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "HooksShared.h"
#include "../utils/Scanner.h"

static constexpr char touchAndKeyboardPatchBytes[] = "\xBA\x01\x00\x00\x00";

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

    if (switchInputDeviceToTouchScreen)
    {
        auto addr = Scanner::Scan(SwitchInputDeviceToTouchAndKeyboardPattern);
        if (addr)
        {
            this->patch = new Patch(addr, touchAndKeyboardPatchBytes, 5);
            this->patch->Apply();
        }
    }
}

void TouchMode::OnUpdate()
{
    this->m_lastState = g_pEnv->TouchMode;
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
