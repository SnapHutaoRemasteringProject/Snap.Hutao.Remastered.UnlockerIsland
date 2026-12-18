#include "GamepadHotSwitchFunc.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../GamepadHotSwitch.h"
#include "../Logger.h"
#include "../hook/HookWndProc.h"
#include "../utils/Scanner.h"
#include "HooksShared.h"
#include <format>

static constexpr char hotSwitchPatchBytes[] = "\xB0\x01";

void GamepadHotSwitchFunc::Initialize()
{
	if (g_pEnv->Offsets.KeyboardMouseInput)
	{
		switchInputDeviceToKeyboardMouse = GetFunctionAddress(g_pEnv->Offsets.KeyboardMouseInput);
	}

	if (g_pEnv->Offsets.JoypadInput)
	{
		switchInputDeviceToJoypad = GetFunctionAddress(g_pEnv->Offsets.JoypadInput);
	}

	if (g_pEnv->Offsets.TouchInput)
	{
		switchInputDeviceToTouchScreen = GetFunctionAddress(g_pEnv->Offsets.TouchInput);
	}

    auto addr = Scanner::Scan(InputHotSwitchPattern, InputHotSwitchPatternOversea);
    if (addr)
    {
        this->patch = new Patch(addr, hotSwitchPatchBytes, 2);
        Log(std::format("[GamepadHotSwitch] Patch at {:p}", addr));
    }
    else if (switchInputDeviceToKeyboardMouse && switchInputDeviceToJoypad)
    {
        GamepadHotSwitch::GetInstance().Initialize();
    }
    else
    {
        Log("[GamepadHotSwitch] Disabled.");
    }
}

void GamepadHotSwitchFunc::OnUpdate()
{
    bool enabled = g_pEnv->GamepadHotSwitch;
    this->m_lastState = enabled;
	if (this->patch)
	{
        this->patch->SetIsPatched(enabled);
	}
    else if (GamepadHotSwitch::GetInstance().IsInitialized())
    {
        GamepadHotSwitch::GetInstance().SetEnabled(enabled);
    }
}

bool GamepadHotSwitchFunc::IsEnabled()
{
	return this->m_lastState != g_pEnv->GamepadHotSwitch;
}
