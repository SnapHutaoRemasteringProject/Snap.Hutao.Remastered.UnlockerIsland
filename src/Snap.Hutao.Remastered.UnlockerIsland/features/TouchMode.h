#pragma once

#include "IFeature.h"
#include "FeatureType.h"
#include "../utils/Patch.h"

class TouchMode : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override { return nullptr; }
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::TOUCH_MODE; }

private:
    BOOL m_lastState = FALSE;
    Patch* patch = nullptr;
};
