#include "EnableSetFps.h"
#include "../framework.h"
#include "../dllmain.h"
#include "../BeyondResist.h"
#include "../Logger.h"
#include "../runtime/RuntimeContext.h"

typedef int(*GetFrameCountFn)();
typedef int(*SetFrameCountFn)(int);

void EnableSetFps::Initialize()
{
    if (g_runtime.getFrameCountAddress)
    {
        MH_CreateHook(g_runtime.getFrameCountAddress, &EnableSetFps::HookGetFrameCount, &g_runtime.originalGetFrameCount);
    }
}

void EnableSetFps::OnUpdate()
{
	if (!g_runtime.setFrameCount)
		return;

	SetFrameCountFn setFrameCountFunc = (SetFrameCountFn)g_runtime.setFrameCount;

	static bool lastResisted = false;
	bool isResisted = CheckResistInBeyd();

	if (isResisted && !lastResisted)
	{
		Log("[EnableSetFps] fps was resisted");
	}
	lastResisted = isResisted;

	if (isResisted)
	{
		// 千星奇域内锁60帧
		setFrameCountFunc(60);
	}
	else if (g_pEnv->EnableSetFps)
	{
		setFrameCountFunc(g_pEnv->TargetFps);
	}
}

void* EnableSetFps::GetHookFunction()
{
	return (void*)&EnableSetFps::HookGetFrameCount;
}

bool EnableSetFps::IsEnabled()
{
	return g_pEnv->EnableSetFps != FALSE;
}

int EnableSetFps::HookGetFrameCount()
{
	if (g_runtime.originalGetFrameCount)
	{
		GetFrameCountFn original = (GetFrameCountFn)g_runtime.originalGetFrameCount;
		int ret = original();
		if (ret >= 60) return 60;
		else if (ret >= 45) return 45;
		else if (ret >= 30) return 30;
		else return ret;
	}
	return 60;
}
