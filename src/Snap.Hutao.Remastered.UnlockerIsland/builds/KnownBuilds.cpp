#include "KnownBuilds.h"
#include <Windows.h>
#include <wincrypt.h>
#include <cstdint>
#include <cstring>
#include <vector>

#pragma comment(lib, "advapi32.lib")


// ---------------------------------------------------------------------------
// Pre-scanned 7.3 RVAs. If the executable SHA-256 matches a known build,
// use these directly instead of scanning the module; unknown builds fall back
// to pattern scanning in Hooks.cpp.
// ---------------------------------------------------------------------------
HookFunctionOffsets g_ChinaOffsets = [] {
    HookFunctionOffsets o{};
    o.SetUid = 0x0B305CE0;
    o.SetFov = 0x01514310;
    o.SetFog = 0x004EBE00;
    o.GetFps = 0x004D24D0;
    o.SetFps = 0x004EBD70;
    o.OpenTeam = 0x0F7E31C0;
    o.OpenTeamAdvanced = 0x0F7CA5B0;
    o.CheckEnter = 0x100B16D0;
    o.QuestBanner = 0x0F2E11B0;
    o.FindObject = 0x004CA590;
    o.ObjectActive = 0x004C95C0;
    o.CameraMove = 0x0CD8EA80;
    o.DamageText = 0x0FDD2F40;
    o.TouchInput = 0x0D7E1180;
    o.KeyboardMouseInput = 0x0D7F2CD0;
    o.JoypadInput = 0x0D7F2E30;
    o.CombineEntry = 0x08F9EFD0;
    o.CombineEntryPartner = 0x09570D00;
    o.SetupResinList = 0x0D5C7510;
    o.ResinList = 0x00000238;
    o.FindString = 0x00497FD0;
    o.PlayerPerspective = 0x09BBDE30;
    o.IsObjectActive = 0x004D37A0;
    o.GameUpdate = 0x14A71E10;
    o.CatherineEntry = 0x082683B0;
    o.SetupPlayerProfilePage = 0x080D1F70;
    o.SetWaterMaskUID = 0x0B626CD0;
    o.FastSkipTalk = 0x0C3946EF;
    o.SetText = 0x151A6040;
    o.AvatarPaimonAppear = 0x0FD532E0;
    o.GetComponent = 0x004CABC0;
    o.PlayerDiveMosaic = 0x08F3E9C1;
    o.GetName = 0x004CEF20;
    o.CheckCanOpenMap = 0x08F9CDE0;
    o.InLevelClockPageOkButtonClicked = 0x0D072370;
    o.InLevelClockPageCloseButtonClicked = 0x07848D90;
    o.ClosePage = 0x00000310;
    o.CatherineOpenDialog = 0x09220C70;
    o.CatherineDialogCtor = 0x092222B0;
    o.ExplorationEntry = 0x0956D810;
    o.AvatarPaimonDisappear = 0x0FD53FC0;
    o.SetupPaimonConfig = 0x080D2E90;
    o.UIEntryConfigStaticBlock = 0x056ED890;
    o.UIEntryConfigStaticField = 0x00031BC8;
    o.UIEntryConfigEntryConfigs = 0x00000018;
    return o;
}();

HookFunctionOffsets g_OverseaOffsets = [] {
    HookFunctionOffsets o{};
    o.SetUid = 0x0B2FC8D0;
    o.SetFov = 0x0150C150;
    o.SetFog = 0x004E6EB0;
    o.GetFps = 0x004CEF30;
    o.SetFps = 0x004E6E20;
    o.OpenTeam = 0x0F7CC9E0;
    o.OpenTeamAdvanced = 0x0F7C47E0;
    o.CheckEnter = 0x100FECD0;
    o.QuestBanner = 0x0F30B5A0;
    o.FindObject = 0x004C2260;
    o.ObjectActive = 0x004C12D0;
    o.CameraMove = 0x0CD78BC0;
    o.DamageText = 0x0FDC8280;
    o.TouchInput = 0x0D7F5340;
    o.KeyboardMouseInput = 0x0D7F51E0;
    o.JoypadInput = 0x0D7E0810;
    o.CombineEntry = 0x08F9AE30;
    o.CombineEntryPartner = 0x0957D210;
    o.SetupResinList = 0x0D5BDF30;
    o.ResinList = 0x00000230;
    o.FindString = 0x00490010;
    o.PlayerPerspective = 0x09BB9BC0;
    o.IsObjectActive = 0x004D0FD0;
    o.GameUpdate = 0x14A81C80;
    o.CatherineEntry = 0x092150E0;
    o.SetupPlayerProfilePage = 0x080C6860;
    o.SetWaterMaskUID = 0x0B5FACD0;
    o.FastSkipTalk = 0x0C388D9F;
    o.SetText = 0x151B3280;
    o.AvatarPaimonAppear = 0x0FD40520;
    o.GetComponent = 0x004C2890;
    o.PlayerDiveMosaic = 0x08F3C544;
    o.GetName = 0x004C6C20;
    o.CheckCanOpenMap = 0x08F991C0;
    o.InLevelClockPageOkButtonClicked = 0x0D063910;
    o.InLevelClockPageCloseButtonClicked = 0x07846190;
    o.ClosePage = 0x00000338;
    o.CatherineOpenDialog = 0x092150E0;
    o.CatherineDialogCtor = 0x00000000;
    o.ExplorationEntry = 0x0958B430;
    o.AvatarPaimonDisappear = 0x0FD3FC00;
    o.SetupPaimonConfig = 0x080C7B40;
    o.UIEntryConfigStaticBlock = 0x056E6850;
    o.UIEntryConfigStaticField = 0x00031CA8;
    o.UIEntryConfigEntryConfigs = 0x00000018;
    return o;
}();

static const KnownGameBuild kKnownGameBuilds[] = {
    {
        "CN 7.3",
        "b77b586ddc5d69ec7f1f70db3c44dcf18fe2a59842f7277427215a4c99f7645e",
        &g_ChinaOffsets,
        0x0D7E11F4,
        0x0A270E60,
        0x0D0723F0,
    },
    {
        "OS 7.3",
        "c4710d789c15879e99c9239d96ed2b8f78fe4d500bfac5e626e50dc63de8b7dc",
        &g_OverseaOffsets,
        0x0D7F53B4,
        0x0A27B1D0,
        0x0D063990,
    },
};

static bool ComputeFileSha256(const wchar_t* path, uint8_t digest[32])
{
    HCRYPTPROV prov = 0;
    HCRYPTHASH hash = 0;
    HANDLE file = INVALID_HANDLE_VALUE;
    std::vector<BYTE> buffer(1024 * 1024);
    bool ok = false;

    if (!CryptAcquireContextW(&prov, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return false;

    if (!CryptCreateHash(prov, CALG_SHA_256, 0, 0, &hash))
    {
        CryptReleaseContext(prov, 0);
        return false;
    }

    file = CreateFileW(path, GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file != INVALID_HANDLE_VALUE)
    {
        for (;;)
        {
            DWORD read = 0;
            if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr))
                break;
            if (read == 0)
            {
                ok = true;
                break;
            }
            if (!CryptHashData(hash, buffer.data(), read, 0))
                break;
        }
        CloseHandle(file);
    }

    if (ok)
    {
        DWORD length = 32;
        ok = CryptGetHashParam(hash, HP_HASHVAL, reinterpret_cast<BYTE*>(digest), &length, 0)
            && length == 32;
    }

    CryptDestroyHash(hash);
    CryptReleaseContext(prov, 0);
    return ok;
}

const KnownGameBuild* GetMatchedKnownBuild()
{
    static bool checked = false;
    static const KnownGameBuild* matched = nullptr;
    if (checked)
        return matched;
    checked = true;

    wchar_t path[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, path, MAX_PATH) == 0)
        return nullptr;

    uint8_t digest[32]{};
    if (!ComputeFileSha256(path, digest))
        return nullptr;

    static constexpr char hexDigits[] = "0123456789abcdef";
    char hex[65]{};
    for (int i = 0; i < 32; ++i)
    {
        hex[i * 2] = hexDigits[digest[i] >> 4];
        hex[i * 2 + 1] = hexDigits[digest[i] & 0x0F];
    }

    for (const auto& build : kKnownGameBuilds)
    {
        if (std::strcmp(hex, build.Sha256) == 0)
        {
            matched = &build;
            break;
        }
    }
    return matched;
}
