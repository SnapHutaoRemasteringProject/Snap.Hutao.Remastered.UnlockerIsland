#include "Constants.h"
#include <string>
#include <list>

std::list<std::wstring> GrassPrefix
{
	L"Area_Ndkl_",
	L"Area_Nt_",
	L"Area_Fd_",
	L"Area_Xm_",
	L"Area_Ly_",
	L"Stages_M",
	L"BigWorld_",
};

std::list<std::wstring> BeyondWhiteList
{
	L"45694132064",
	L"24339714898",
	L"41376171429",
	L"15605228819", // 剑斗木桩
	L"7448990007",  // B站的一个木桩
	L"24196747524",
};

const char* PAIMON_PATH = "/EntityRoot/OtherGadgetRoot/NPC_Guide_Paimon(Clone)";
const char* DIVE_PAIMON_PATH = "/EntityRoot/OtherGadgetRoot/NPC_Guide_Paimon_Dive(Clone)";
const char* BEYD_PAIMON_PATH = "/EntityRoot/OtherGadgetRoot/Beyd_NPC_Kanban_Paimon(Clone)";
const char* PROFILE_LAYER_PATH = "/Canvas/Pages/PlayerProfilePage";
const char* PROFILE_UID_PATH = "/Canvas/Pages/PlayerProfilePage/GrpProfile/Right/GrpPlayerCard/UID/Layout/PlayerID";
const char* PROFILE_NAME_PATH = "/Canvas/Pages/PlayerProfilePage/GrpProfile/Right/GrpPlayerCard/Layout/PlayerName/TxtName";
const char* PROFILE_BIRTHDAY_PATH = "/Canvas/Pages/PlayerProfilePage/GrpProfile/Right/GrpPlayerCard/Layout/Birthday/TxtDate";
const char* CHAT_DIALOG_PATH = "/Canvas/Dialogs/DialogLayer(Clone)/ChatDialog";
const char* FRIEND_PAGE_PATH = "/Canvas/Pages/FriendPage";
const char* UID_PATH = "/BetaWatermarkCanvas(Clone)/Panel/TxtUID";
const char* QUEST_BANNER_PATH = "/Canvas/Pages/InLevelMapPage/GrpMap/GrpPointTips/Layout/QuestBanner";
const char* SYNTHESIS_PAGE_NAME = "SynthesisPage";
const char* EXPLORATION_PAGE_ID = "0";

const wchar_t* BEYOND_TEXT_COLOR_ORIGINAL = L"#FFFFFF99";
const wchar_t* BEYOND_TEXT_COLOR_GREEN = L"#00FF00FF";
