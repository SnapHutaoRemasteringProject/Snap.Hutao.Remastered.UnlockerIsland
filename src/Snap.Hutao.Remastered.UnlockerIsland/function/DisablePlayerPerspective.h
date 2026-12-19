#pragma once

#include "IFeature.h"
#include "FunctionType.h"

class DisablePlayerPerspective : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FunctionType GetFunctionType() override { return FunctionType::DISABLE_PLAYER_PERSPECTIVE; }

    static void HookPlayerPerspective(void* rcx, bool display);
};
