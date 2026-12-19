#pragma once

#include "IFeature.h"
#include "FeatureType.h"

class CatherineRedirect : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override {}
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::CATHERINE_REDIRECT; }

    static void HookCatherineEntry(void* self);
    static bool HookDailyDialog(void* self, int32_t index, const void* method);

    static void HookDialogCtor(void* self, void* method);

private:
    static bool OpenDialog();
    static bool OpenExplorationPage();
    static bool IsRedirectEnabled();

    static uint32_t s_callCount;
    static bool s_redirecting;
    static void* s_dialogSystem;
};
