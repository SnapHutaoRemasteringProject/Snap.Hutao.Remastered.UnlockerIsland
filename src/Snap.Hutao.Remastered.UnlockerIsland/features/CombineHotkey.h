#pragma once

#include "IFeature.h"
#include "FeatureType.h"

class CombineHotkey : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::COMBINE_HOTKEY; }

    static void HookCraftEntry(void* pThis);
};
