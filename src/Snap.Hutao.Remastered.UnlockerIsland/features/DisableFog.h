#pragma once

#include "IFeature.h"
#include "FeatureType.h"

class DisableFog : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override { return nullptr; }
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::DISABLE_FOG; }
};
