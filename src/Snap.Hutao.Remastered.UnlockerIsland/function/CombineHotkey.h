#pragma once

#include "IFeature.h"
#include "FunctionType.h"

class CombineHotkey : public IFeature
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override;
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FunctionType GetFunctionType() override { return FunctionType::COMBINE_HOTKEY; }

    static void HookCraftEntry(void* pThis);
};
