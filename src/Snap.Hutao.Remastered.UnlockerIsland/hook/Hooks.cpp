#include "Hooks.h"
#include "CoreHooks.h"
#include "FeatureRegistry.h"

#include "../framework.h"
#include "../runtime/RuntimeContext.h"
#include "../patterns/Patterns.h"
#include "../builds/KnownBuilds.h"
#include "../utils/Scanner.h"
#include "../Logger.h"

#include <cstring>
#include <cstdint>
#include <Windows.h>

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
// Runtime context population
// ===================================================================

static LPVOID OffsetToAddress(DWORD offset)
{
    if (!offset)
        return nullptr;
    return reinterpret_cast<LPVOID>(
        reinterpret_cast<uintptr_t>(GetFunctionAddress(offset)));
}

static void ResolveRuntimeContext(const HookFunctionOffsets& offsets)
{
    g_runtime.findString = OffsetToAddress(offsets.FindString);
    g_runtime.findGameObject = OffsetToAddress(offsets.FindObject);
    g_runtime.setActive = OffsetToAddress(offsets.ObjectActive);
    g_runtime.getActive = OffsetToAddress(offsets.IsObjectActive);
    g_runtime.getName = OffsetToAddress(offsets.GetName);

    g_runtime.switchInputDeviceToTouchScreen = OffsetToAddress(offsets.TouchInput);
    g_runtime.switchInputDeviceToKeyboardMouse = OffsetToAddress(offsets.KeyboardMouseInput);
    g_runtime.switchInputDeviceToJoypad = OffsetToAddress(offsets.JoypadInput);

    g_runtime.craftEntryPartner = OffsetToAddress(offsets.CombineEntryPartner);
    g_runtime.craftEntryAddress = OffsetToAddress(offsets.CombineEntry);
    g_runtime.checkCanOpenMap = OffsetToAddress(offsets.CheckCanOpenMap);
    g_runtime.checkCanOpenMapAddress = OffsetToAddress(offsets.CheckCanOpenMap);
    g_runtime.checkCanEnter = OffsetToAddress(offsets.CheckEnter);
    g_runtime.openTeamPageAccordingly = OffsetToAddress(offsets.OpenTeamAdvanced);
    g_runtime.openTeamAddress = OffsetToAddress(offsets.OpenTeam);

    g_runtime.avatarPaimonAppear = OffsetToAddress(offsets.AvatarPaimonAppear);
    g_runtime.avatarPaimonDisappearAddress = OffsetToAddress(offsets.AvatarPaimonDisappear);

    g_runtime.inLevelClockPageCloseButtonClicked = OffsetToAddress(offsets.InLevelClockPageCloseButtonClicked);
    g_runtime.inLevelClockPageOkButtonClickedAddress = OffsetToAddress(offsets.InLevelClockPageOkButtonClicked);

    g_runtime.setupQuestBannerAddress = OffsetToAddress(offsets.QuestBanner);
    g_runtime.setupPlayerProfilePageAddress = OffsetToAddress(offsets.SetupPlayerProfilePage);
    g_runtime.eventCameraMoveAddress = OffsetToAddress(offsets.CameraMove);
    g_runtime.showOneDamageTextExAddress = OffsetToAddress(offsets.DamageText);
    g_runtime.setupResinListAddress = OffsetToAddress(offsets.SetupResinList);
    g_runtime.getFrameCountAddress = OffsetToAddress(offsets.GetFps);
    g_runtime.playerPerspectiveAddress = OffsetToAddress(offsets.PlayerPerspective);
    g_runtime.setupPaimonConfigAddress = OffsetToAddress(offsets.SetupPaimonConfig);

    g_runtime.catherineEntryAddress = OffsetToAddress(offsets.CatherineEntry);
    g_runtime.catherineOpenDialog = OffsetToAddress(offsets.CatherineOpenDialog);
    g_runtime.catherineDialogCtorAddress = OffsetToAddress(offsets.CatherineDialogCtor);
    g_runtime.explorationPageEntry = OffsetToAddress(offsets.ExplorationEntry);

    g_runtime.fastSkipTalkCallSite = OffsetToAddress(offsets.FastSkipTalk);
    g_runtime.playerDiveMosaicCallSite = OffsetToAddress(offsets.PlayerDiveMosaic);

    g_runtime.setFrameCount = OffsetToAddress(offsets.SetFps);
    g_runtime.fnDisplayFog = OffsetToAddress(offsets.SetFog);

    g_runtime.resinListFieldOffset = offsets.ResinList;
    g_runtime.uiEntryConfigStaticBlock = offsets.UIEntryConfigStaticBlock;
    g_runtime.uiEntryConfigStaticField = offsets.UIEntryConfigStaticField;
    g_runtime.uiEntryConfigEntryConfigs = offsets.UIEntryConfigEntryConfigs;
}

static void ResolveSpecialFeatureAddresses(const KnownGameBuild* known)
{
    if (known)
    {
        if (known->TouchAndKeyboardCallSite)
        {
            g_runtime.touchAndKeyboardCallSite = OffsetToAddress(known->TouchAndKeyboardCallSite);
        }
        if (known->InputHotSwitch)
        {
            g_runtime.inputHotSwitchPatchAddress = OffsetToAddress(known->InputHotSwitch);
        }
        if (known->ClosePageFunction)
        {
            g_runtime.inLevelClockPageClosePageFunction = OffsetToAddress(known->ClosePageFunction);
        }
        return;
    }

    g_runtime.touchAndKeyboardCallSite = Scanner::Scan(
        SwitchInputDeviceToTouchAndKeyboardPattern,
        SwitchInputDeviceToTouchAndKeyboardPatternOversea);
    g_runtime.inputHotSwitchPatchAddress = Scanner::Scan(
        InputHotSwitchPattern,
        InputHotSwitchPatternOversea);
    g_runtime.inLevelClockPageClosePageFunction = Scanner::Scan(InLevelClockPageClosePagePattern);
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
    ResolveRuntimeContext(*offsets);
    ResolveSpecialFeatureAddresses(knownBuild);

    RegisterBuiltInFeatures();
    InitializeRegisteredFeatures();

    // Set up the master SetFov dispatch hook
    if (offsets->SetFov)
    {
        LPVOID changeFovAddr = GetFunctionAddress(offsets->SetFov);
        if (changeFovAddr)
        {
            MH_CreateHook(changeFovAddr, MasterHookSetFov, &g_runtime.originalSetFov);
        }
    }

    // Set up the SetUID hook
    if (offsets->SetUid)
    {
        LPVOID setUIDAddr = GetFunctionAddress(offsets->SetUid);
        if (setUIDAddr)
        {
            MH_CreateHook(setUIDAddr, HookSetUID, &g_runtime.originalSetUID);
        }
    }

    // Set up the GameUpdate hook
    if (offsets->GameUpdate)
    {
        LPVOID gameUpdateAddr = GetFunctionAddress(offsets->GameUpdate);
        if (gameUpdateAddr)
        {
            MH_CreateHook(gameUpdateAddr, HookGameUpdate, &g_runtime.originalGameUpdate);
        }
    }

    // Set up the SetWaterMaskUID hook (string-driven resist detection)
    if (offsets->SetWaterMaskUID)
    {
        LPVOID setWaterMaskUIDAddr = GetFunctionAddress(offsets->SetWaterMaskUID);
        if (setWaterMaskUIDAddr)
        {
            MH_CreateHook(setWaterMaskUIDAddr, HookSetWaterMaskUID, &g_runtime.originalSetWaterMaskUID);
        }
    }
}
