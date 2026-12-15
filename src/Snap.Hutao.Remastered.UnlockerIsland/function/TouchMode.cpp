#include "TouchMode.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../Logger.h"
#include "HooksShared.h"
#include "../utils/UnityUtils.h"

void TouchMode::Initialize()
{
    if (g_pEnv->Offsets.TouchInput)
    {
        switchInputDeviceToTouchScreen = GetFunctionAddress(g_pEnv->Offsets.TouchInput);
    }
}

void TouchMode::OnUpdate()
{
    if (gameUpdateInit && !touchScreenInit && g_pEnv->TouchMode && switchInputDeviceToTouchScreen)
    {
        touchScreenInit = true;
        SwitchInputDevice(switchInputDeviceToTouchScreen, MoleMole::DeviceType::TouchScreen);
    }
}

bool TouchMode::IsEnabled()
{
    return g_pEnv->TouchMode != FALSE;
}
