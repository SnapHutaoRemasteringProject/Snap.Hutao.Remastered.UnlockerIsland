#pragma once

#include "../il2cpp/MoleMole/DeviceType.h"

void* FindGameObject(const char* name);
void SetInputDeviceContext(void* staticFields, unsigned int instanceOffset);
void SwitchInputDevice(void* function, MoleMole::DeviceType device);
void* GetPaimonAppearReceiver();
void InitializeActorAccess(bool isOversea);
