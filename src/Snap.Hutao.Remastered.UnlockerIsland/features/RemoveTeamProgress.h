#pragma once

#include "IFeature.h"
#include "FeatureType.h"

class RemoveTeamProgress : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override {}
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::REMOVE_TEAM_PROGRESS; }

    static void HookOpenTeam();
};
