#include "FeatureRegistry.h"

#include "../BeyondResist.h"
#include "../runtime/RuntimeContext.h"
#include "../features/FovOverride.h"
#include "../features/DisablePlayerPerspective.h"
#include "../features/DisablePlayerDiveMosaic.h"
#include "../features/DisableFog.h"
#include "../features/EnableSetFps.h"
#include "../features/RemoveTeamProgress.h"
#include "../features/HideQuestBanner.h"
#include "../features/DisableCameraMove.h"
#include "../features/DisableDamageText.h"
#include "../features/TouchMode.h"
#include "../features/ResinItem.h"
#include "../features/DisplayPaimon.h"
#include "../features/HidePlayerInfo.h"
#include "../features/HideGrass.h"
#include "../features/GamepadHotSwitchFunc.h"
#include "../features/InLevelClockPageSpeedUp.h"
#include "../features/CombineHotkey.h"
#include "../features/WeakMapCheck.h"
#include "../features/FastSkipTalk.h"
#include "../features/CatherineRedirect.h"
#include "../features/LegacyPaimonMenu.h"

#include <vector>

static std::vector<IFeature*> g_features;

void RegisterBuiltInFeatures()
{
    g_features.push_back(new FovOverride());
    g_features.push_back(new DisablePlayerPerspective());
    g_features.push_back(new DisablePlayerDiveMosaic());
    g_features.push_back(new DisableFog());
    g_features.push_back(new EnableSetFps());
    g_features.push_back(new RemoveTeamProgress());
    g_features.push_back(new HideQuestBanner());
    g_features.push_back(new DisableCameraMove());
    g_features.push_back(new DisableDamageText());
    g_features.push_back(new TouchMode());
    g_features.push_back(new ResinItem());
    g_features.push_back(new DisplayPaimon());
    g_features.push_back(new HidePlayerInfo());
    g_features.push_back(new HideGrass());
    g_features.push_back(new GamepadHotSwitchFunc());
    g_features.push_back(new InLevelClockPageSpeedUp());
    g_features.push_back(new CombineHotkey());
    g_features.push_back(new WeakMapCheck());
    g_features.push_back(new FastSkipTalk());
    g_features.push_back(new CatherineRedirect());
    g_features.push_back(new LegacyPaimonMenu());
}

void InitializeRegisteredFeatures()
{
    for (auto* feature : g_features)
    {
        feature->Initialize();
    }
}

void DispatchFeatureUpdate()
{
    g_runtime.isResistedLastFrame = CheckResistInBeyd();

    for (auto* feature : g_features)
    {
        if (feature->IsEnabled())
        {
            feature->OnUpdate();
        }
    }
}
