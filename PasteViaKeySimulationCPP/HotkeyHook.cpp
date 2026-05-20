#include "HotkeyHook.h"
#include <thread>

HotkeyHook* HotkeyHook::s_instance = nullptr;

HotkeyHook::HotkeyHook(std::function<void()> callback)
    : m_callback(std::move(callback))
{
    s_instance = this;

    // GetModuleHandle(nullptr) returns the HINSTANCE of the current .exe,
    // which is equivalent to Process.GetCurrentProcess().MainModule in C#.
    m_hook = SetWindowsHookExW(
        WH_KEYBOARD_LL,
        LowLevelKeyboardProc,
        GetModuleHandleW(nullptr),
        /*dwThreadId=*/0);  // 0 = all threads on the desktop
}

HotkeyHook::~HotkeyHook()
{
    if (m_hook)
    {
        UnhookWindowsHookEx(m_hook);
        m_hook = nullptr;
    }
    if (s_instance == this)
        s_instance = nullptr;
}

LRESULT CALLBACK HotkeyHook::LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN))
    {
        const auto* kbs = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);

        const bool ctrl  = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        const bool shift = (GetAsyncKeyState(VK_SHIFT)   & 0x8000) != 0;
        const bool v     = (kbs->vkCode == 'V');

        if (ctrl && shift && v && s_instance)
        {
            // Fire the callback on a separate thread so we return from
            // the hook proc immediately (matching C#'s ThreadPool.QueueUserWorkItem).
            // The lambda captures a copy of m_callback so it is safe even
            // if the hook is destroyed on another thread.
            auto cb = s_instance->m_callback;
            std::thread([cb]() { cb(); }).detach();

            // Return 1 to suppress the key event (prevent apps from seeing it).
            return 1;
        }
    }

    // Pass the event along to the next hook in the chain.
    return CallNextHookEx(
        s_instance ? s_instance->m_hook : nullptr,
        nCode, wParam, lParam);
}
