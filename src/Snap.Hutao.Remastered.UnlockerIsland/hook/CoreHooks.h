#pragma once

#include <Windows.h>
#include "../framework.h"

void MasterHookSetFov(void* a1, float changeFovValue);
void HookGameUpdate(void* pThis);
void HookSetUID(void* pThis, uint32_t uid);
void HookSetWaterMaskUID(void* pThis, Il2CppString* text, bool flag);
