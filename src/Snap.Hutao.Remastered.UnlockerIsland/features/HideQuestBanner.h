#pragma once

#include "IFeature.h"
#include "FeatureType.h"

class HideQuestBanner : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override {}
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::HIDE_QUEST_BANNER; }

    static void HookSetupQuestBanner(void* pThis);
};
