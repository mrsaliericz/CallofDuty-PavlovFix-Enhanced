#pragma once
#include <cstddef>

// Both plain HUD strings and message cells (colour in the high byte).
template<class Buffer>
inline void StripPadBrackets(Buffer& text)
{
    auto ch = [&](std::size_t i) { return text[i] & 255; };
    std::size_t out = 0;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        if (ch(i) == '[' && i + 2 < text.size())
        {
            auto pos = i + 1;
            if (i + 7 < text.size() && ch(pos) == 'H' && ch(pos+1) == 'O' &&
                ch(pos+2) == 'L' && ch(pos+3) == 'D' && ch(pos+4) == ' ')
                pos += 5;
            const auto code = ch(pos);
            if (ch(pos+1) == ']' && ((code >= 1 && code <= 8) ||
                (code >= 14 && code <= 31) || code == 127))
            {
                while (++i <= pos) text[out++] = text[i];
                continue;
            }
        }
        text[out++] = text[i];
    }
    text.resize(out);
}
