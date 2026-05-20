#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

namespace KeyboardSimulator
{
    /// <summary>
    /// Types the given text by simulating individual key presses via SendInput.
    /// Newlines (\r\n or \r) are normalized to \n and sent as VK_RETURN.
    /// All other characters are sent as Unicode events.
    /// </summary>
    /// <param name="text">Text to type.</param>
    /// <param name="delayMs">Delay between each character in milliseconds (1 ms recommended for RDP).</param>
    void TypeText(const std::wstring& text, int delayMs = 0);
}
