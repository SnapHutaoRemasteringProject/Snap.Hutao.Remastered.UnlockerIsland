#include "GamepadHotSwitch.h"
#include "hook/HookWndProc.h"
#include "Logger.h"
#include <format>

GamepadHotSwitch::GamepadHotSwitch()
{
}

GamepadHotSwitch::~GamepadHotSwitch()
{
    Shutdown();
}

GamepadHotSwitch& GamepadHotSwitch::GetInstance()
{
    static GamepadHotSwitch instance;
    return instance;
}

bool GamepadHotSwitch::IsInitialized() const
{
    return m_hThread != nullptr;
}

bool GamepadHotSwitch::Initialize()
{
    if (IsInitialized())
    {
        Log("[GamepadHotSwitch] Already initialized");
        return true;
    }

    if (!InitializeXInput())
        return false;

    m_isExiting = false;
    m_hThread = CreateThread(nullptr, 0, [](LPVOID lpParam) -> DWORD
    {
        GamepadHotSwitch* pThis = (GamepadHotSwitch*)lpParam;
        pThis->MainThread();
        return 0;
    }, this, 0, nullptr);

    if (!m_hThread)
    {
        Log(std::format("[GamepadHotSwitch] Failed to create thread {:x}", GetLastError()));

        FreeLibrary(m_hXInput);
        m_hXInput = nullptr;
        m_XInputGetKeystroke = nullptr;

        return false;
    }

    Log("[GamepadHotSwitch] Initialized successfully");
    return true;
}

void GamepadHotSwitch::Shutdown()
{
    if (!IsInitialized())
        return;

    m_isExiting = true;
    m_enabled = false;

    WaitForSingleObject(m_hThread, 100);
    CloseHandle(m_hThread);
    m_hThread = nullptr;

    // XInput is intentionally not unloaded.

    // Do not log: g_pEnv is already unmapped (DLL_PROCESS_DETACH).
}

void GamepadHotSwitch::SetEnabled(bool enabled)
{
    m_enabled = enabled;
}

void GamepadHotSwitch::ProcessWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (!m_enabled)
        return;

    ULONGLONG currentTime = GetTickCount64();
    switch (msg)
    {
    case WM_KILLFOCUS:
        m_pauseUntilTime = MAXULONGLONG;
        break;
    case WM_SETFOCUS:
        m_pauseUntilTime = currentTime + SWITCH_DELAY_MS;
        break;
    case WM_WINDOWPOSCHANGING:
        if (m_pauseUntilTime != MAXULONGLONG)
            m_pauseUntilTime = currentTime + SWITCH_DELAY_MS;
        break;

    case WM_MOUSEMOVE:
        if (m_lastMousePos != lParam)
        {
            m_lastMousePos = lParam;
            if (currentTime > m_pauseUntilTime)
                m_mouseActivity = true;
        }
        break;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_XBUTTONDOWN:
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
        if (currentTime > m_pauseUntilTime)
            m_mouseActivity = true;
        break;
    }
}

bool GamepadHotSwitch::InitializeXInput()
{
    static constexpr const char* dlls[] =
    {
        "XInputUap.dll", "XInput1_4.dll", "XInput1_3.dll",
    };

    for (const char* name : dlls)
    {
        HMODULE h = LoadLibraryA(name);
        if (!h)
            continue;

        auto fn = reinterpret_cast<decltype(m_XInputGetKeystroke)>(
            GetProcAddress(h, "XInputGetKeystroke"));

        if (fn)
        {
            m_hXInput = h;
            m_XInputGetKeystroke = fn;
            Log(std::format("[GamepadHotSwitch] XInput library {} loaded", name));
            return true;
        }

        FreeLibrary(h);
    }

    Log("[GamepadHotSwitch] Failed to load XInput library");
    return false;
}

bool GamepadHotSwitch::IsXInputControllerActive() const
{
    if (!m_XInputGetKeystroke)
        return false;

    XINPUT_KEYSTROKE keystroke{};
    if (m_XInputGetKeystroke(XUSER_INDEX_ANY, 0, &keystroke) == ERROR_SUCCESS)
    {
        return keystroke.VirtualKey != 0;
    }
    return false;
}

bool GamepadHotSwitch::IsMouseActive()
{
    if (m_mouseActivity)
    {
        m_mouseActivity = false;
        return true;
    }
    return false;
}

void GamepadHotSwitch::SendSwitchMessage(bool toGamepad)
{
    if (isGamepadMode == toGamepad)
        return;

    isGamepadMode = toGamepad;

    HWND hWnd = GetUnityMainWindow();
    if (hWnd)
    {
        PostMessageW(hWnd,
            toGamepad ? WM_GAMEPAD_ACTIVATED : WM_MOUSE_ACTIVATED,
            (WPARAM)0, (LPARAM)0);
    }
}

void GamepadHotSwitch::MainThread()
{
    while (!m_isExiting)
    {
        Sleep(50);
        ULONGLONG currentTime = GetTickCount64();
        if (!m_enabled || currentTime <= m_pauseUntilTime)
        {
            continue;
        }

        if (IsXInputControllerActive())
            m_lastGamepadActivityTime = currentTime;
        if (IsMouseActive())
            m_lastKeyboardMouseActivityTime = currentTime;

        if (m_lastGamepadActivityTime > m_lastKeyboardMouseActivityTime + SWITCH_DELAY_MS)
            SendSwitchMessage(true);
        else if (m_lastKeyboardMouseActivityTime > m_lastGamepadActivityTime + SWITCH_DELAY_MS)
            SendSwitchMessage(false);
    }
}
