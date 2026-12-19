#pragma once

#include "IFeature.h"
#include "FeatureType.h"
#include "../utils/Patch.h"

class GamepadHotSwitchFunc : public IFeature
{
public:
	void Initialize() override;
	void OnUpdate() override;
	void* GetHookFunction() override { return nullptr; }
	bool IsEnabled() override;
	void SetEnabled(bool enabled) override { (void)enabled; }
	FeatureType GetFeatureType() override { return FeatureType::GAMEPAD_HOT_SWITCH; }

private:
	BOOL m_lastState = FALSE;
	Patch* patch = nullptr;
};
