#pragma once

#include "IFeature.h"
#include "FeatureType.h"

class DisablePlayerPerspective : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::DISABLE_PLAYER_PERSPECTIVE; }

    static void HookPlayerPerspective(void* rcx, bool display);
};
