#pragma once

#include "IFunction.h"
#include "FunctionType.h"

class TouchMode : public IFunction
{
public:
    void Initialize() override;
    void OnUpdate() override;
    void* GetHookFunction() override { return nullptr; }
    bool IsEnabled() override;
    void SetEnabled(bool enabled) override { (void)enabled; }
    FunctionType GetFunctionType() override { return FunctionType::TOUCH_MODE; }

private:
    BOOL enabled = false;
};
