#pragma once

#include "IFeature.h"
#include "FeatureType.h"
#include "../utils/Patch.h"

class FastSkipTalk : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::FAST_SKIP_TALK; }

private:
    Patch* patch = nullptr;
    bool m_lastState = false;
};
