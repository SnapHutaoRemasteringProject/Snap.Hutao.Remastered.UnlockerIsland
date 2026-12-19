#include "GamepadHotSwitchFunc.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../GamepadHotSwitch.h"
#include "../Logger.h"
#include "../hook/HookWndProc.h"
#include "../runtime/RuntimeContext.h"
#include <format>

static constexpr char hotSwitchPatchBytes[] = "\xB0\x01";

void GamepadHotSwitchFunc::Initialize()
{
    void* addr = g_runtime.inputHotSwitchPatchAddress;
    if (addr)
    {
        this->patch = new Patch(addr, hotSwitchPatchBytes, 2);
        Log(std::format("[GamepadHotSwitch] Patch at {:p}", addr));
    }
    else if (g_runtime.switchInputDeviceToKeyboardMouse && g_runtime.switchInputDeviceToJoypad)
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
