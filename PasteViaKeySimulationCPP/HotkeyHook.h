#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <functional>

/// <summary>
/// Installs a WH_KEYBOARD_LL hook and fires a callback whenever
/// Ctrl + Shift + V is pressed. The hotkey is suppressed so the target
/// application does not also receive it.
///
/// The owning thread must run a Win32 message loop (GetMessage / DispatchMessage)
/// for the low-level hook to receive events.
/// </summary>
class HotkeyHook
{
public:
    explicit HotkeyHook(std::function<void()> callback);
    ~HotkeyHook();

    // Non-copyable, non-movable
    HotkeyHook(const HotkeyHook&)            = delete;
    HotkeyHook& operator=(const HotkeyHook&) = delete;

private:
    HHOOK                  m_hook{};
    std::function<void()>  m_callback;

    // Only one hook may exist at a time; the static proc uses this pointer.
    static HotkeyHook*     s_instance;

    static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
};
