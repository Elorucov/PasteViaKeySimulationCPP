#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <thread>

#include "Constants.h"
#include "HotkeyHook.h"
#include "KeyboardSimulator.h"

// ---------------------------------------------------------------------------
// Clipboard helpers
// ---------------------------------------------------------------------------

/// <summary>
/// Reads plain Unicode text from the clipboard.
/// Returns an empty string when the clipboard contains no text.
/// </summary>
static std::wstring GetClipboardText()
{
    if (!OpenClipboard(nullptr))
        return {};

    std::wstring result;

    if (HANDLE hData = GetClipboardData(CF_UNICODETEXT))
    {
        if (auto* ptr = static_cast<const wchar_t*>(GlobalLock(hData)))
        {
            result = ptr;
            GlobalUnlock(hData);
        }
    }

    CloseClipboard();
    return result;
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

int WINAPI WinMain(HINSTANCE /*hInstance*/, HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/, int /*nCmdShow*/)
{
    // -----------------------------------------------------------------------
    // Single-instance guard (equivalent to the C# Mutex pattern)
    // -----------------------------------------------------------------------
    HANDLE hMutex = CreateMutexW(nullptr, /*bInitialOwner=*/TRUE, Constants::MUTEX_NAME);

    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        MessageBoxW(nullptr,
            L"Another instance of the application is already running.",
            Constants::APP_NAME,
            MB_OK | MB_ICONERROR);

        if (hMutex) CloseHandle(hMutex);
        return 1;
    }

    // -----------------------------------------------------------------------
    // Install the global hotkey hook
    // -----------------------------------------------------------------------
    HotkeyHook hook([]()
    {
        std::wstring text = GetClipboardText();
        if (text.empty()) return;

        // Brief pause so the user has time to release Ctrl + Shift + V
        // before we start injecting input events.
        Sleep(100);

        KeyboardSimulator::TypeText(text, /*delayMs=*/1); // 1 ms needed for RDP
    });

    // -----------------------------------------------------------------------
    // Welcome dialog
    // -----------------------------------------------------------------------
    MessageBoxW(nullptr,
        L"Press Ctrl + Shift + V to paste text from clipboard "
        L"by simulating physical key presses.\n\n"
        L"Developed by Elchin Orujov. https://elor.top\n\n"
        L"You are using the C++ version of the original PasteViaKeySimulation project.",
        Constants::APP_NAME,
        MB_OK | MB_ICONINFORMATION);

    // -----------------------------------------------------------------------
    // Message loop
    // WH_KEYBOARD_LL requires the installing thread to pump messages so that
    // Windows can deliver hook notifications. This replaces Application.Run().
    // -----------------------------------------------------------------------
    MSG msg;
    int ret;
    while ((ret = GetMessageW(&msg, nullptr, 0, 0)) != 0)
    {
        if (ret == -1) break;           // GetMessage error
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // -----------------------------------------------------------------------
    // Clean up
    // -----------------------------------------------------------------------
    ReleaseMutex(hMutex);
    CloseHandle(hMutex);
    return 0;
}
