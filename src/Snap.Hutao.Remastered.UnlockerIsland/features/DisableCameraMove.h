#pragma once

#include "IFeature.h"
#include "FeatureType.h"

class DisableCameraMove : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override {}
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FeatureType GetFeatureType() override { return FeatureType::DISABLE_CAMERA_MOVE; }

    static bool HookEventCameraMove(void* pThis, void* event);
};
