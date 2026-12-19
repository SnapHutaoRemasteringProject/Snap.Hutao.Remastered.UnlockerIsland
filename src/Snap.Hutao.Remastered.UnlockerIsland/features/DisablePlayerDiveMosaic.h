#pragma once

#include "IFeature.h"
#include "FeatureType.h"
#include "../utils/Patch.h"

class DisablePlayerDiveMosaic : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::DISABLE_PLAYER_DIVE_MOSAIC; }

    static void HookPlayerDiveMosaic(void* a1, float a2);

private:
    Patch* patch = nullptr;
};
