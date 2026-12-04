#include "GamepadHotSwitchFunc.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../GamepadHotSwitch.h"
#include "../Logger.h"
#include "../hook/HookWndProc.h"
#include "../utils/Scanner.h"
#include "../utils/UnityUtils.h"
#include "HooksShared.h"
#include <format>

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

	if (g_pEnv->Offsets.FindString)
	{
		findString = GetFunctionAddress(g_pEnv->Offsets.FindString);
	}

	if (g_pEnv->Offsets.FindObject)
	{
		findGameObject = GetFunctionAddress(g_pEnv->Offsets.FindObject);
	}

	if (g_pEnv->Offsets.IsObjectActive)
	{
		if (!getActive)
		{
			getActive = GetFunctionAddress(g_pEnv->Offsets.IsObjectActive);
		}
	}

    LPVOID addr = (LPVOID)GetFunctionAddress(g_pEnv->IsOversea ? 0x12808200 : 0x127E9180);// 7.2.0
    if (!memcmp(addr, "\x31\xC0\xC3\x66\x66\x66\x66\x2E\x0F\x1F\x84\x00\x00\x00\x00\x00", 16))
    {
        this->patch = new Patch(addr, "\xB0\x01", 2);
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
    this->m_enabled = enabled;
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
	return this->m_enabled != g_pEnv->GamepadHotSwitch;
}
