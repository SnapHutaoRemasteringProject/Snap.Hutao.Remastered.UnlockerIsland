#pragma once

#include "FeatureType.h"
#include "../framework.h"

class IFeature
{
public:
	virtual ~IFeature() = default;
	virtual void Initialize() = 0;
	virtual void OnUpdate() = 0;
	virtual void* GetHookFunction() = 0;
	virtual bool IsEnabled() = 0;
	virtual void SetEnabled(bool enabled) = 0;
	virtual FeatureType GetFeatureType() = 0;
};