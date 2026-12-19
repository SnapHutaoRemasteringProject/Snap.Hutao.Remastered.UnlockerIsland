#pragma once

#include "IFeature.h"
#include "FeatureType.h"
#include "../framework.h"

class DisableDamageText : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override {}
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::DISABLE_DAMAGE_TEXT; }

    static void HookShowOneDamageTextEx(void* pThis, int type_, int damageType, int showType, float damage, Il2CppString* showText, void* worldPos, void* attackee, int elementReactionType, bool showCritical, float scale, bool isSelf, bool isCritical, float duration, const void* method);
};
