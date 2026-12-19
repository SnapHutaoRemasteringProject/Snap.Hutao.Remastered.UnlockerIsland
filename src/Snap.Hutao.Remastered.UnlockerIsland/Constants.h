#pragma once
#include <string>
#include <list>
#include "HookFunctionOffsets.h"

extern std::list<std::wstring> GrassPrefix;
extern std::list<std::wstring> BeyondWhiteList;

extern const char* PAIMON_PATH;
extern const char* DIVE_PAIMON_PATH;
extern const char* BEYD_PAIMON_PATH;
extern const char* PROFILE_LAYER_PATH;
extern const char* PROFILE_UID_PATH;
extern const char* PROFILE_NAME_PATH;
extern const char* PROFILE_BIRTHDAY_PATH;
extern const char* CHAT_DIALOG_PATH;
extern const char* FRIEND_PAGE_PATH;
extern const char* UID_PATH;
extern const char* QUEST_BANNER_PATH;
extern const char* SYNTHESIS_PAGE_NAME;
extern const char* EXPLORATION_PAGE_ID;

extern const wchar_t* BEYOND_TEXT_COLOR_ORIGINAL;
extern const wchar_t* BEYOND_TEXT_COLOR_GREEN;

extern std::string GetFrameCountPattern;
extern std::string SetFrameCountPattern;
extern std::string SetFovPattern;
extern std::string InputHotSwitchPattern;
extern std::string InputHotSwitchPatternOversea;
extern std::string SwitchInputDeviceToTouchAndKeyboardPattern;
extern std::string SwitchInputDeviceToTouchAndKeyboardPatternOversea;
extern std::string SwitchInputDeviceToTouchScreenPattern;
extern std::string SwitchInputDeviceToTouchScreenPatternOversea;
extern std::string SwitchInputDeviceToKeyboardPattern;
extern std::string SwitchInputDeviceToKeyboardPatternOversea;
extern std::string SwitchInputDeviceToJoypadPattern;
extern std::string SwitchInputDeviceToJoypadPatternOversea;
extern std::string SetupQuestBannerPattern;
extern std::string SetupQuestBannerPatternOversea;
extern std::string FindGameObjectPattern;
extern std::string SetActivePattern;
extern std::string EventCameraMovePattern;
extern std::string ShowOneDamageTextExPattern;
extern std::string DisplayFogPattern;
extern std::string PlayerPerspectivePattern;
extern std::string PlayerDiveMosaicPattern;
extern std::string PlayerDiveMosaicPatternOversea;
extern std::string DisplayEffectPattern;
extern std::string FindStringPattern;
extern std::string CraftEntryPartnerPattern;
extern std::string CraftEntryPartnerPatternOversea;
extern std::string CraftEntryPattern;
extern std::string CheckCanEnterPattern;
extern std::string OpenTeamPageAccordinglyPattern;
extern std::string OpenTeamPattern;
extern std::string CheckCanOpenMapPattern;
extern std::string GetNamePattern;
extern std::string GameUpdatePattern;
extern std::string IsActivePattern;
extern std::string SetUIDPattern;
extern std::string ClosePageCallerPattern;
extern std::string SetupResinListPattern;
extern std::string InLevelClockPageOkButtonClickedPattern;
extern std::string InLevelClockPageOkButtonClickedPatternOversea;
extern std::string InLevelClockPageCloseButtonClickedPattern;
extern std::string InLevelClockPageCloseButtonClickedPatternOversea;
extern std::string InLevelClockPageClosePagePattern;
extern std::string GetComponentPattern;
extern std::string AvatarPaimonAppearPattern;
extern std::string AvatarPaimonDisappearPattern;
extern std::string SetTextPattern;
extern std::string SetWaterMaskUIDPattern;
extern std::string SetupPlayerProfilePagePattern;
extern std::string SetupPlayerProfilePagePatternOversea;
extern std::string FastSkipTalkPattern;
extern std::string SetupPaimonConfigPattern;
extern std::string CatherineEntryPattern;
extern std::string CatherineEntryPatternOversea;
extern std::string CatherineOpenDialogPattern;
extern std::string CatherineOpenDialogPatternOversea;
extern std::string CatherineDialogCtorPattern;
extern std::string ExplorationEntryPattern;
extern std::string CatherineDialogCtorPatternOversea;
extern std::string ExplorationEntryPatternOversea;

// Hardcoded offsets (used when game does not provide offsets via shared memory)
extern HookFunctionOffsets g_ChinaOffsets;
extern HookFunctionOffsets g_OverseaOffsets;

struct KnownGameBuild
{
    const char* Name;
    const char* Sha256;
    const HookFunctionOffsets* Offsets;
    DWORD TouchAndKeyboardCallSite;
    DWORD InputHotSwitch;
    DWORD ClosePageFunction;
};

// Returns the pre-scanned offset table when the running game executable's
// SHA-256 matches a known build; returns nullptr when pattern scanning is needed.
const KnownGameBuild* GetMatchedKnownBuild();
