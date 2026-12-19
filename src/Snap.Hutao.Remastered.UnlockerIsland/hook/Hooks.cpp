#include "Hooks.h"

#include "../framework.h"
#include "../function/HooksShared.h"
#include "../function/FovOverride.h"
#include "../function/DisablePlayerPerspective.h"
#include "../function/DisablePlayerDiveMosaic.h"
#include "../function/DisableFog.h"
#include "../function/EnableSetFps.h"
#include "../function/RemoveTeamProgress.h"
#include "../function/HideQuestBanner.h"
#include "../function/DisableCameraMove.h"
#include "../function/DisableDamageText.h"
#include "../function/TouchMode.h"
#include "../function/ResinItem.h"
#include "../function/DisplayPaimon.h"
#include "../function/HidePlayerInfo.h"
#include "../function/HideGrass.h"
#include "../function/GamepadHotSwitchFunc.h"
#include "../function/InLevelClockPageSpeedUp.h"
#include "../function/CombineHotkey.h"
#include "../function/WeakMapCheck.h"
#include "../function/FastSkipTalk.h"
#include "../function/CatherineRedirect.h"
#include "../function/LegacyPaimonMenu.h"

#include "../BeyondResist.h"
#include "../utils/Task.h"
#include "../utils/Scanner.h"
#include "../utils/UnityUtils.h"
#include "../Logger.h"
#include "../hook/HookWndProc.h"

#include <vector>
#include <cstring>
#include <cstdint>
#include <Windows.h>

// Offsets are defined in Constants.cpp (g_ChinaOffsets / g_OverseaOffsets)

// ===================================================================
// Shared globals (defined here, declared extern in HooksShared.h)
// ===================================================================

// Core utilities
LPVOID findString = nullptr;
LPVOID findGameObject = nullptr;
LPVOID setActive = nullptr;
LPVOID getActive = nullptr;
LPVOID getName = nullptr;

// Input switching
LPVOID switchInputDeviceToTouchScreen = nullptr;
LPVOID switchInputDeviceToKeyboardMouse = nullptr;
LPVOID switchInputDeviceToJoypad = nullptr;
LPVOID touchAndKeyboardCallSite = nullptr;
LPVOID inputHotSwitchPatchAddress = nullptr;

// Craft / Combine
LPVOID craftEntryPartner = nullptr;
LPVOID checkCanOpenMap = nullptr;

// Team
LPVOID checkCanEnter = nullptr;
LPVOID openTeamPageAccordingly = nullptr;

// Paimon display
LPVOID avatarPaimonAppear = nullptr;

// InLevelClockPage
LPVOID inLevelClockPageCloseButtonClicked = nullptr;
LPVOID inLevelClockPageClosePageFunction = nullptr;

// State flags
bool gameUpdateInit = false;
bool isResistedLastFrame = false;

// Craft menu request flag
bool requestOpenCraft = false;

// ===================================================================
// Original trampolines (set by MH_CreateHook in function Initialize())
// ===================================================================
LPVOID originalGetFrameCount = nullptr;
LPVOID originalSetFov = nullptr;
LPVOID originalPlayerPerspective = nullptr;
LPVOID originalPlayerDiveMosaic = nullptr;
LPVOID originalSetupQuestBanner = nullptr;
LPVOID originalEventCameraMove = nullptr;
LPVOID originalShowOneDamageTextEx = nullptr;
LPVOID originalCraftEntry = nullptr;
LPVOID originalCheckCanOpenMap = nullptr;
LPVOID originalOpenTeam = nullptr;
LPVOID originalSetUID = nullptr;
LPVOID originalSetActive = nullptr;
LPVOID originalSetupResinList = nullptr;
LPVOID originalInLevelClockPageOkButtonClicked = nullptr;
LPVOID originalGameUpdate = nullptr;
LPVOID originalSetWaterMaskUID = nullptr;
LPVOID originalSetupPlayerProfilePage = nullptr;
LPVOID originalAvatarPaimonDisappear = nullptr;

// Non-hooked call targets
LPVOID setFrameCount = nullptr;
LPVOID fnDisplayFog = nullptr;

// Catherine redirect（定义在这里，声明在 function/HooksShared.h）
LPVOID catherineOpenDialog = nullptr;
LPVOID explorationPageEntry = nullptr;
LPVOID originalCatherineEntry = nullptr;
LPVOID originalCatherineDialogCtor = nullptr;

// Legacy Paimon menu（定义在这里，声明在 function/HooksShared.h）
LPVOID originalSetupPaimonConfig = nullptr;

// ===================================================================
// Function registry & dispatch
// ===================================================================
static std::vector<IFeature*> g_functions;

typedef void (*SetFovFn)(void*, float);
typedef void (*UpdateFn)(void*);
typedef void (*SetUidFn)(void*, uint32_t);
typedef void (*SetWaterMaskUIDFn)(void*, Il2CppString*, bool);

static void DispatchUpdate()
{
	bool isResisted = CheckResistInBeyd();

	isResistedLastFrame = isResisted;

	// Dispatch OnUpdate to all registered functions
	for (auto* func : g_functions)
	{
		if (func->IsEnabled())
		{
			func->OnUpdate();
		}
	}
}

DWORD ScanPlayerDiveMosaic()
{
	void* caller = Scanner::Scan(PlayerDiveMosaicPattern, PlayerDiveMosaicPatternOversea);
	void* displayEffect = Scanner::Scan(DisplayEffectPattern);

	if (!caller || !displayEffect)
		return 0;

	// 7.2 的 0x800 窗口碰巧落在第 6 个效果调用上；7.3 函数布局变了，
	// 第 7 个 call 前移进了窗口，但第 6 个才是水下马赛克对应的效果句柄。
	// 该分支由 "mov ecx, 2Ah; call ..." (42 号条件) 守卫，在 7.2/7.3
	// 机器码里都紧邻同一分支，用它作锚点定位对应的 DisplayEffect 调用。
	const uint8_t* code = static_cast<const uint8_t*>(caller);
	__try
	{
		for (int i = 0; i + 5 <= 0xC00; ++i)
		{
			if (code[i] != 0xB9 || code[i + 1] != 0x2A ||
				code[i + 2] != 0x00 || code[i + 3] != 0x00 || code[i + 4] != 0x00)
			{
				continue;
			}

			for (int j = i + 5; j < 0xC00 - 4 && j < i + 0x300; ++j)
			{
				if (!IsCallOpcode(const_cast<uint8_t*>(code + j)))
					continue;

				void* target = Scanner::ResolveRelative(
					const_cast<uint8_t*>(code + j), 1, 5);
				if (target == displayEffect)
				{
					return (DWORD)GetVirtualAddress((INT64)(code + j));
				}
			}
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return 0;
	}

	return 0;
}

// The list rebuild method clears and fills the managed list. Read the field
// displacement from its first null-checked list load.
static DWORD FindResinListFieldOffset(LPVOID function)
{
    if (!function)
        return 0;

    const uint8_t* code = static_cast<const uint8_t*>(function);
    __try
    {
        for (int i = 0; i + 12 <= 0x60; ++i)
        {
            if (code[i] == 0x48 && code[i + 1] == 0x8B &&
                code[i + 2] == 0x8E &&
                code[i + 7] == 0x48 && code[i + 8] == 0x85 && code[i + 9] == 0xC9 &&
                (code[i + 10] == 0x74 || (code[i + 10] == 0x0F && code[i + 11] == 0x84)))
            {
                DWORD displacement;
                memcpy(&displacement, code + i + 3, sizeof(displacement));
                return displacement;
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return 0;
    }
    return 0;
}

// 7.3 把对话冷却检查内联成了独立函数，并在 Skip 控制器里调用两次：
//   call Check ; test al,al ; jz ...
//   ...
//   call Check ; test al,al ; jz return
// 返回第二次调用的 call 指令地址；FastSkipTalk 会把这次调用重定向到
// 忽略冷却时间但仍保留对话有效性检查的实现（对应 7.2 里 NOP 掉第二处 jbe）。
static void* FindDialogueCooldownCall(void* function)
{
    if (!function)
        return nullptr;

    const uint8_t* code = static_cast<const uint8_t*>(function);
    __try
    {
        void* previousTarget = nullptr;

        for (int i = 0; i + 11 <= 0x200; ++i)
        {
            if (code[i] != 0xE8)
                continue;

            if (!(code[i + 5] == 0x84 && code[i + 6] == 0xC0 &&
                  (code[i + 7] == 0x74 || (code[i + 7] == 0x0F && code[i + 8] == 0x84))))
            {
                continue;
            }

            void* target = Scanner::ResolveRelative(const_cast<uint8_t*>(code + i), 1, 5);
            if (!target)
                continue;

            if (target == previousTarget)
                return const_cast<uint8_t*>(code + i);

            previousTarget = target;
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return nullptr;
    }
    return nullptr;
}

// ===================================================================
// Pattern-scan offset resolver
// Overrides whatever offsets the test or fallback tables provided
// with values obtained via pattern scanning. Functions that have no
// pattern remain at their fallback value (which may be 0 / nullptr).
// ===================================================================

static void ResolveOffsetsFromPatterns(HookFunctionOffsets& offsets)
{
	ZeroMemory(&offsets, sizeof(offsets));
    // ---- Direct-address patterns (scan result IS the function) ----

    auto ScanDirect = [&](const std::string& pattern, DWORD& out, const std::string& overseaPattern = std::string())
    {
        if (pattern.empty()) return;
        if (auto* addr = overseaPattern.empty() ? Scanner::Scan(pattern) : Scanner::Scan(pattern, overseaPattern))
            out = (DWORD)GetVirtualAddress((INT64)addr);
    };

    ScanDirect(SetFovPattern,                          offsets.SetFov);
	ScanDirect(SwitchInputDeviceToTouchScreenPattern,  offsets.TouchInput, SwitchInputDeviceToTouchScreenPatternOversea);
	ScanDirect(SwitchInputDeviceToKeyboardPattern,     offsets.KeyboardMouseInput, SwitchInputDeviceToKeyboardPatternOversea);
	ScanDirect(SwitchInputDeviceToJoypadPattern,       offsets.JoypadInput, SwitchInputDeviceToJoypadPatternOversea);
    ScanDirect(SetupQuestBannerPattern,                offsets.QuestBanner, SetupQuestBannerPatternOversea);
    ScanDirect(FindGameObjectPattern,                  offsets.FindObject);
    ScanDirect(SetActivePattern,                       offsets.ObjectActive);
    ScanDirect(IsActivePattern,                        offsets.IsObjectActive);
    ScanDirect(SetUIDPattern,                          offsets.SetUid);
    ScanDirect(SetWaterMaskUIDPattern,                 offsets.SetWaterMaskUID);
    ScanDirect(SetupPlayerProfilePagePattern,          offsets.SetupPlayerProfilePage, SetupPlayerProfilePagePatternOversea);
    ScanDirect(EventCameraMovePattern,                 offsets.CameraMove);
    ScanDirect(ShowOneDamageTextExPattern,             offsets.DamageText);
    ScanDirect(FindStringPattern,                      offsets.FindString);
    ScanDirect(CraftEntryPartnerPattern,               offsets.CombineEntryPartner, CraftEntryPartnerPatternOversea);
    ScanDirect(CraftEntryPattern,                      offsets.CombineEntry);
    ScanDirect(CheckCanEnterPattern,                   offsets.CheckEnter);
    ScanDirect(OpenTeamPageAccordinglyPattern,         offsets.OpenTeamAdvanced);
    ScanDirect(OpenTeamPattern,                        offsets.OpenTeam);
    ScanDirect(GetNamePattern,                         offsets.GetName);
    ScanDirect(GameUpdatePattern,                      offsets.GameUpdate);
    ScanDirect(InLevelClockPageOkButtonClickedPattern,  offsets.InLevelClockPageOkButtonClicked, InLevelClockPageOkButtonClickedPatternOversea);
    ScanDirect(InLevelClockPageCloseButtonClickedPattern, offsets.InLevelClockPageCloseButtonClicked, InLevelClockPageCloseButtonClickedPatternOversea);
	ScanDirect(GetComponentPattern,                     offsets.GetComponent);
	ScanDirect(AvatarPaimonAppearPattern,               offsets.AvatarPaimonAppear);
	ScanDirect(AvatarPaimonDisappearPattern,            offsets.AvatarPaimonDisappear);
	ScanDirect(PlayerPerspectivePattern,                offsets.PlayerPerspective);
	ScanDirect(SetTextPattern,                          offsets.SetText);
    offsets.PlayerDiveMosaic = ScanPlayerDiveMosaic();

    // ---- REL (relative-call) patterns ----
    // Scan finds a CALL (E8) instruction; ResolveRelative gives the target.

    auto ScanRel = [&](const std::string& pattern, DWORD& out)
    {
        if (pattern.empty()) return;
        if (auto* addr = Scanner::Scan(pattern))
            if (auto* target = Scanner::ResolveRelative(addr))
                out = (DWORD)GetVirtualAddress((INT64)target);
    };

    ScanRel(GetFrameCountPattern,      offsets.GetFps);
    ScanRel(SetFrameCountPattern,      offsets.SetFps);
    ScanDirect(DisplayFogPattern,      offsets.SetFog);
    //ScanRel(PlayerPerspectivePattern,  offsets.PlayerPerspective);
    ScanDirect(SetupResinListPattern,   offsets.SetupResinList);
    ScanDirect(CheckCanOpenMapPattern, offsets.CheckCanOpenMap);

    // ---- Derived data offsets (read from code at a fixed offset) ----

    // ClosePage = *(int32_t*)(ClosePageCallerPattern_result + 0x23)
    if (!ClosePageCallerPattern.empty())
    {
        if (auto* addr = Scanner::Scan(ClosePageCallerPattern))
            offsets.ClosePage = Scanner::ReadFieldOffset(addr, 0x23);
    }

    if (!FastSkipTalkPattern.empty())
    {
        if (auto* funcAddr = Scanner::Scan(FastSkipTalkPattern))
        {
            if (auto* cooldownCall = FindDialogueCooldownCall(funcAddr))
            {
                offsets.FastSkipTalk = (DWORD)GetVirtualAddress((INT64)cooldownCall);
            }
            else
            {
                Log("FastSkipTalk: cooldown check call not found in function - feature disabled");
            }
        }
    }

    if (offsets.SetupResinList != 0)
    {
        auto* funcAddr = GetFunctionAddress(offsets.SetupResinList);
        if (funcAddr)
        {
            offsets.ResinList = FindResinListFieldOffset(funcAddr);
            if (offsets.ResinList == 0)
            {
                Log("ResinList: field offset not found in SetupResinList - resin filtering disabled");
            }
        }
    }
    // If SetupResinList couldn't be resolved, ResinList stays as fallback.
}

// ===================================================================
// 凯瑟琳重定向用到的偏移
//
// 一条特征码同时适配国服/国际服（同版本）；换版本要重新生成，
// 方法见 docs/catherine-redirect-version-guide.md。
// 这四个字段是后加的，外部 Provider 通常不填；所以无论 ProvideOffsets 与否，
// 这里都补扫一遍（只补 0 值的，已有就跳过）。
// ===================================================================
static void ResolveCatherineOffsetsFromPatterns(HookFunctionOffsets& offsets)
{
	auto ScanIfMissing = [&](const std::string& pattern, DWORD& out)
	{
		if (out != 0 || pattern.empty())
		{
			return;
		}

		if (auto* addr = Scanner::Scan(pattern))
		{
			out = (DWORD)GetVirtualAddress((INT64)addr);
		}
	};

    ScanIfMissing(CatherineEntryPattern,      offsets.CatherineEntry);
    ScanIfMissing(CatherineEntryPatternOversea, offsets.CatherineEntry);
    ScanIfMissing(CatherineOpenDialogPattern, offsets.CatherineOpenDialog);
    ScanIfMissing(CatherineOpenDialogPatternOversea, offsets.CatherineOpenDialog);

	ScanIfMissing(CatherineDialogCtorPattern,         offsets.CatherineDialogCtor);
	ScanIfMissing(CatherineDialogCtorPatternOversea,  offsets.CatherineDialogCtor);
	ScanIfMissing(ExplorationEntryPattern,            offsets.ExplorationEntry);
	ScanIfMissing(ExplorationEntryPatternOversea,     offsets.ExplorationEntry);
}

// ===================================================================
// 旧版派蒙菜单用到的偏移
//
// SetupPaimonConfig 重建列表之前，会从游戏自己的静态缓存里取
// UIEntryConfig。7.2 的机器码形状：
//
//     mov rax, [rip+disp32]      ; 静态块
//     mov rax, [rax+disp32]      ; UIEntryConfig 实例
//     test rax, rax
//     je ...
//     mov r13, [rax+disp8]       ; entryConfigs
//
// 这三个偏移每个版本都不一样，所以扫描到函数后直接从机器码里解析；
// 换版本时只需要更新 SetupPaimonConfigPattern 这一条特征码。
// ===================================================================
static constexpr int kUIEntryConfigScanLimit = 0x600;
static constexpr int kUIEntryConfigAccessSize = 38;

// 访问序列里各条指令的偏移。
static constexpr int kStaticBlockMov = 0;
static constexpr int kStaticBlockDisp = 3;
static constexpr int kStaticBlockMovSize = 7;
static constexpr int kStaticFieldMov = 7;
static constexpr int kStaticFieldDisp = 10;

// 模块镜像不会超过 1GB；用来过滤明显不成立的 RIP 目标。
static constexpr INT64 kMaxModuleRva = 0x40000000;

static bool MatchesUIEntryConfigAccess(const uint8_t* code, DWORD& entryConfigs)
{
	// mov rax, [rip+disp32]
	if (code[kStaticBlockMov] != 0x48 ||
		code[kStaticBlockMov + 1] != 0x8B ||
		code[kStaticBlockMov + 2] != 0x05)
	{
		return false;
	}

	// mov rax, [rax+disp32]
	if (code[kStaticFieldMov] != 0x48 ||
		code[kStaticFieldMov + 1] != 0x8B ||
		code[kStaticFieldMov + 2] != 0x80)
	{
		return false;
	}

	// 7.3 checks the object with test before reading entryConfigs.
	// Earlier builds can check a member with cmp instead.
	int test = 14;
	if (code[test] == 0x48 && code[test + 1] == 0x83 &&
		code[test + 2] == 0x78 && code[test + 3] == 0x10 && code[test + 4] == 0)
		test += 2;
	else if (code[test] != 0x48 || code[test + 1] != 0x85 || code[test + 2] != 0xC0)
	{
		return false;
	}

	// The compiler can emit either a short or a near conditional branch.
	int mov = test + 3;
	if (code[mov] == 0x74)
		mov += 2;
	else if (code[mov] == 0x0F && code[mov + 1] == 0x84)
		mov += 6;
	else
		return false;

	// 7.3 checks entryConfigs before reading the first list. The branch
	// displacement can change when the compiler lays out the function.
	if (code[mov] == 0x48 && code[mov + 1] == 0x83 &&
		code[mov + 2] == 0x78 && code[mov + 3] == 0x10 && code[mov + 4] == 0)
	{
		mov += 5;
		if (code[mov] == 0x74)
			mov += 2;
		else if (code[mov] == 0x0F && code[mov + 1] == 0x84)
			mov += 6;
		else
			return false;
	}

	// The destination register varies between builds. The source is [rax+disp8].
	if ((code[mov] != 0x48 && code[mov] != 0x4C) ||
		code[mov + 1] != 0x8B || (code[mov + 2] & 0xC7) != 0x40)
	{
		return false;
	}

	entryConfigs = code[mov + 3];
	return true;
}

static bool TryResolveUIEntryConfigAccess(const void* function,
	DWORD& staticBlock,
	DWORD& staticField,
	DWORD& entryConfigs)
{
	if (function == nullptr || g_hModule == nullptr)
	{
		return false;
	}

	const auto* code = (const uint8_t*)function;

	__try
	{
		for (int offset = 0; offset + kUIEntryConfigAccessSize <= kUIEntryConfigScanLimit; ++offset)
		{
			const uint8_t* access = code + offset;
			DWORD entry = 0;
			if (!MatchesUIEntryConfigAccess(access, entry))
			{
				continue;
			}

			void* block = Scanner::ResolveRelative(
				(void*)(access + kStaticBlockMov), kStaticBlockDisp, kStaticBlockMovSize);
			if (block == nullptr)
			{
				continue;
			}

			const auto rva = GetVirtualAddress((INT64)block);
			if (rva <= 0 || rva > kMaxModuleRva)
			{
				continue;
			}

			DWORD field = 0;
			memcpy(&field, access + kStaticFieldDisp, sizeof(field));
			if (field == 0)
			{
				continue;
			}

			staticBlock = (DWORD)rva;
			staticField = field;
			entryConfigs = entry;
			return true;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}

	return false;
}

static void ResolveLegacyPaimonMenuOffsetsFromPatterns(HookFunctionOffsets& offsets)
{
	if (offsets.SetupPaimonConfig == 0)
	{
		if (auto* addr = Scanner::Scan(SetupPaimonConfigPattern))
		{
			offsets.SetupPaimonConfig = (DWORD)GetVirtualAddress((INT64)addr);
		}
	}

	if (offsets.SetupPaimonConfig == 0)
	{
		return;
	}

	if (offsets.UIEntryConfigStaticBlock != 0 &&
		offsets.UIEntryConfigStaticField != 0 &&
		offsets.UIEntryConfigEntryConfigs != 0)
	{
		return;
	}

	auto* function = (const void*)GetFunctionAddress(offsets.SetupPaimonConfig);
	DWORD staticBlock = 0;
	DWORD staticField = 0;
	DWORD entryConfigs = 0;

	if (!TryResolveUIEntryConfigAccess(function, staticBlock, staticField, entryConfigs))
	{
		Log("LegacyPaimonMenu: UIEntryConfig access not found in SetupPaimonConfig - feature disabled");
		offsets.SetupPaimonConfig = 0;
		return;
	}

	offsets.UIEntryConfigStaticBlock = staticBlock;
	offsets.UIEntryConfigStaticField = staticField;
	offsets.UIEntryConfigEntryConfigs = entryConfigs;
}


// ===================================================================
// Master SetFov hook — also serves as the main per-frame dispatch
// ===================================================================
static void MasterHookSetFov(void* a1, float changeFovValue)
{
	if (!gameUpdateInit)
	{
		gameUpdateInit = true;
	}

	DispatchUpdate();

	// FOV override (must be done here because it modifies the parameter)
	if (changeFovValue > 30.0f && g_pEnv->EnableSetFov && !CheckResistInBeyd())
	{
		changeFovValue = g_pEnv->FieldOfView;
	}

	if (originalSetFov)
	{
		SetFovFn original = (SetFovFn)originalSetFov;
		original(a1, changeFovValue);
	}
}

// ===================================================================
// GameUpdate hook — Task ticking + resist monitoring
// ===================================================================
static void HookGameUpdate(void* pThis)
{
	bool isResisted = CheckResistInBeyd();

	isResistedLastFrame = isResisted;

	if (!GetUnityMainWindow())
	{
		InitializeWndProcHooks();
	}

	Task::Tick();

	if (originalGameUpdate)
	{
		UpdateFn original = (UpdateFn)originalGameUpdate;
		original(pThis);
	}
}

// ===================================================================
// SetUID hook — capture UID from game
// ===================================================================
static void HookSetUID(void* pThis, uint32_t uid)
{
	g_pEnv->Uid = uid;

	if (originalSetUID)
	{
		SetUidFn original = (SetUidFn)originalSetUID;
		original(pThis, uid);
	}
}

// ===================================================================
// SetWaterMaskUID hook — string-driven resist detection
// ===================================================================
static void HookSetWaterMaskUID(void* pThis, Il2CppString* text, bool flag)
{
	// Run even when text is null: exiting 千星奇域 may clear the watermark
	// UID (null), which must also lift the resist state.
	CacheResistState(text);

	if (originalSetWaterMaskUID)
	{
		SetWaterMaskUIDFn original = (SetWaterMaskUIDFn)originalSetWaterMaskUID;
		original(pThis, text, flag);
	}

	// Hide the watermark UID object after it has been (re)set.
	HidePlayerInfo::HideUidWatermark();
}

// ===================================================================
// Public API
// ===================================================================
void RequestOpenCraft()
{
	requestOpenCraft = true;
}

// ===================================================================
// SetupHooks — create all IFeature instances, initialize, set up hooks
// ===================================================================
static void ResolveSpecialFeatureAddresses(const KnownGameBuild* known)
{
	if (known)
	{
		if (known->TouchAndKeyboardCallSite)
		{
			touchAndKeyboardCallSite = reinterpret_cast<LPVOID>(
				reinterpret_cast<uintptr_t>(GetFunctionAddress(known->TouchAndKeyboardCallSite)));
		}
		if (known->InputHotSwitch)
		{
			inputHotSwitchPatchAddress = reinterpret_cast<LPVOID>(
				reinterpret_cast<uintptr_t>(GetFunctionAddress(known->InputHotSwitch)));
		}
		if (known->ClosePageFunction)
		{
			inLevelClockPageClosePageFunction = reinterpret_cast<LPVOID>(
				reinterpret_cast<uintptr_t>(GetFunctionAddress(known->ClosePageFunction)));
		}
		return;
	}

	touchAndKeyboardCallSite = Scanner::Scan(
		SwitchInputDeviceToTouchAndKeyboardPattern,
		SwitchInputDeviceToTouchAndKeyboardPatternOversea);
	inputHotSwitchPatchAddress = Scanner::Scan(
		InputHotSwitchPattern,
		InputHotSwitchPatternOversea);
	inLevelClockPageClosePageFunction = Scanner::Scan(InLevelClockPageClosePagePattern);
}

void SetupHooks()
{
	// Choose which offsets to use based on ProvideOffsets flag
	HookFunctionOffsets* offsets = &g_pEnv->Offsets;
	const KnownGameBuild* knownBuild = GetMatchedKnownBuild();
	bool usedPreScannedOffsets = false;
	if (!g_pEnv->ProvideOffsets)
	{
		if (knownBuild)
		{
			*offsets = *knownBuild->Offsets;
			usedPreScannedOffsets = true;
			Logf("Offsets: matched pre-scanned build %s; using embedded RVAs.", knownBuild->Name);
		}
		else
		{
			Log("Offsets: executable hash not matched; falling back to pattern scanning.");
			ResolveOffsetsFromPatterns(*offsets);
		}
	}

	if (!usedPreScannedOffsets)
	{
		ResolveCatherineOffsetsFromPatterns(*offsets);
		ResolveLegacyPaimonMenuOffsetsFromPatterns(*offsets);
	}

	g_pEnv->Offsets = *offsets;
	ResolveSpecialFeatureAddresses(knownBuild);

	// Create and register all IFeature instances
	// Order does not matter; each reads from g_pEnv->Offsets in Initialize()
	g_functions.push_back(new FovOverride());
	g_functions.push_back(new DisablePlayerPerspective());
	g_functions.push_back(new DisablePlayerDiveMosaic());
	g_functions.push_back(new DisableFog());
	g_functions.push_back(new EnableSetFps());
	g_functions.push_back(new RemoveTeamProgress());
	g_functions.push_back(new HideQuestBanner());
	g_functions.push_back(new DisableCameraMove());
	g_functions.push_back(new DisableDamageText());
	g_functions.push_back(new TouchMode());
	g_functions.push_back(new ResinItem());
	g_functions.push_back(new DisplayPaimon());
	g_functions.push_back(new HidePlayerInfo());
	g_functions.push_back(new HideGrass());
	g_functions.push_back(new GamepadHotSwitchFunc());
	g_functions.push_back(new InLevelClockPageSpeedUp());
	g_functions.push_back(new CombineHotkey());
	g_functions.push_back(new WeakMapCheck());
	g_functions.push_back(new FastSkipTalk());
	g_functions.push_back(new CatherineRedirect());
	g_functions.push_back(new LegacyPaimonMenu());

	// Initialize all functions (resolves offsets, creates MinHook hooks)
	for (auto* func : g_functions)
	{
		func->Initialize();
	}

	// Set up the master SetFov dispatch hook
	if (offsets->SetFov)
	{
		LPVOID changeFovAddr = GetFunctionAddress(offsets->SetFov);
		if (changeFovAddr)
		{
			MH_CreateHook(changeFovAddr, MasterHookSetFov, &originalSetFov);
		}
	}

	// Set up the SetUID hook
	if (offsets->SetUid)
	{
		LPVOID setUIDAddr = GetFunctionAddress(offsets->SetUid);
		if (setUIDAddr)
		{
			MH_CreateHook(setUIDAddr, HookSetUID, &originalSetUID);
		}
	}

	// Set up the GameUpdate hook
	if (offsets->GameUpdate)
	{
		LPVOID gameUpdateAddr = GetFunctionAddress(offsets->GameUpdate);
		if (gameUpdateAddr)
		{
			MH_CreateHook(gameUpdateAddr, HookGameUpdate, &originalGameUpdate);
		}
	}

	// Set up the SetWaterMaskUID hook (string-driven resist detection)
	if (offsets->SetWaterMaskUID)
	{
		LPVOID setWaterMaskUIDAddr = GetFunctionAddress(offsets->SetWaterMaskUID);
		if (setWaterMaskUIDAddr)
		{
			MH_CreateHook(setWaterMaskUIDAddr, HookSetWaterMaskUID, &originalSetWaterMaskUID);
		}
	}
}
