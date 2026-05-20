#include "KeyboardSimulator.h"
#include <vector>

namespace
{
    // Builds a Unicode keyboard INPUT event (keydown or keyup).
    // wScan carries the UTF-16 code unit; wVk must be 0 per MSDN.
    INPUT MakeUnicodeInput(wchar_t ch, bool keyUp)
    {
        INPUT inp{};
        inp.type        = INPUT_KEYBOARD;
        inp.ki.wVk      = 0;
        inp.ki.wScan    = static_cast<WORD>(ch);
        inp.ki.dwFlags  = KEYEVENTF_UNICODE | (keyUp ? KEYEVENTF_KEYUP : 0u);
        return inp;
    }

    // Builds a virtual-key INPUT event (keydown or keyup).
    INPUT MakeVkInput(WORD vk, bool keyUp)
    {
        INPUT inp{};
        inp.type        = INPUT_KEYBOARD;
        inp.ki.wVk      = vk;
        inp.ki.wScan    = 0;
        inp.ki.dwFlags  = keyUp ? KEYEVENTF_KEYUP : 0u;
        return inp;
    }

    // Returns a flat list of INPUT pairs (keydown + keyup) for each character.
    // '\n' is mapped to VK_RETURN; everything else uses Unicode events.
    std::vector<INPUT> BuildInputs(const std::wstring& text)
    {
        std::vector<INPUT> inputs;
        inputs.reserve(text.size() * 2);

        for (wchar_t ch : text)
        {
            if (ch == L'\n')
            {
                inputs.push_back(MakeVkInput(VK_RETURN, /*keyUp=*/false));
                inputs.push_back(MakeVkInput(VK_RETURN, /*keyUp=*/true));
            }
            else
            {
                inputs.push_back(MakeUnicodeInput(ch, /*keyUp=*/false));
                inputs.push_back(MakeUnicodeInput(ch, /*keyUp=*/true));
            }
        }
        return inputs;
    }

    // Normalizes \r\n and bare \r to \n.
    std::wstring NormalizeLineEndings(const std::wstring& text)
    {
        std::wstring result;
        result.reserve(text.size());

        for (size_t i = 0; i < text.size(); ++i)
        {
            if (text[i] == L'\r')
            {
                result += L'\n';
                if (i + 1 < text.size() && text[i + 1] == L'\n')
                    ++i; // skip the \n in \r\n
            }
            else
            {
                result += text[i];
            }
        }
        return result;
    }

} // anonymous namespace

void KeyboardSimulator::TypeText(const std::wstring& text, int delayMs)
{
    if (text.empty()) return;

    const std::wstring normalized = NormalizeLineEndings(text);
    const std::vector<INPUT> inputs = BuildInputs(normalized);

    if (delayMs <= 0)
    {
        // Send all events at once
        SendInput(static_cast<UINT>(inputs.size()), const_cast<INPUT*>(inputs.data()), sizeof(INPUT));
    }
    else
    {
        // Send one character (two events: keydown + keyup) at a time, with a delay in between.
        // The 1 ms per-character delay is needed for correct behaviour over RDP.
        for (size_t i = 0; i + 1 < inputs.size(); i += 2)
        {
            INPUT pair[2] = { inputs[i], inputs[i + 1] };
            SendInput(2, pair, sizeof(INPUT));
            Sleep(static_cast<DWORD>(delayMs));
        }
    }
}
