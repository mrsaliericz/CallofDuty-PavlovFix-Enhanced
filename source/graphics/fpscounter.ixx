module;

#include <common.hxx>
#include <cstdio>
#include <vector>
#include <cstring>

export module fpscounter;

import common;
import settings;
import logging;
import hudfixes;
import postprocess;

struct GameAddresses
{
    // SCR_UpdateScreen, ahead of the renderer's end frame call, with the menus and the console drawn.
    uintptr_t nEndFrame;
    uint8_t bEndFrame[8];

    // The renderer's draw text export, two behind its text width one.
    uintptr_t nDrawText;

    // The ui module. The renderer asks it for the font, and faults without one.
    uintptr_t nUiModule;
};

static constexpr GameAddresses kBase
{
    0x004105FD, { 0xA1, 0xA4, 0x55, 0x4E, 0x01, 0x8B, 0x48, 0x20 }, 0x01426E3C, 0x014BD648
};
static constexpr GameAddresses kUO
{
    0x0041180D, { 0xA1, 0x84, 0x70, 0x80, 0x04, 0x8B, 0x48, 0x20 }, 0x0482E064, 0x0482DF44
};
static constexpr GameAddresses kBaseMP
{
    0x00418B9D, { 0xA1, 0xA4, 0x2A, 0x91, 0x01, 0x8B, 0x48, 0x20 }, 0x0148BB74, 0x018E2B5C
};
static constexpr GameAddresses kUOMP
{
    0x0041A04D, { 0xA1, 0x64, 0x90, 0x92, 0x04, 0x8B, 0x48, 0x20 }, 0x0495817C, 0x04957F24
};

static const auto& g = ForGame(kBase, kUO, kBaseMP, kUOMP);

// Picks the HUD font size that fits the resolution.
static constexpr int32_t nFontNormal = 1;

// As Overlord Fix, in the 640x480 space. Text scale 1 is 48 high.
static constexpr float fCounterSize = 15.0f;
static constexpr float fMargin = 8.0f;
static constexpr float fScaleUnit = 48.0f;

static constexpr float aWhite[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
static constexpr float aBlack[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

using DrawText_t = void(__cdecl*)(float fX, float fY, int32_t nFont, float fScale, const float* pColor,
    const char* szText, float fSpacing, int32_t nMaxChars, int32_t nStyle);

using TextWidth_t = int32_t(__cdecl*)(const char* szText, int32_t nFont, float fScale, float fSpacing, int32_t nMaxChars);

static SafetyHookMid EndFrameHook{};

// Frames over the last half second, so the number holds still long enough to read.
static float FrameRate()
{
    static LARGE_INTEGER frequency{}, start{};
    static int32_t nFrames = 0;
    static float fFps = 0.0f;

    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!frequency.QuadPart)
    {
        QueryPerformanceFrequency(&frequency);
        start = now;
    }

    nFrames++;
    const auto fElapsed = static_cast<float>(now.QuadPart - start.QuadPart) / frequency.QuadPart;
    if (fElapsed >= 0.5f)
    {
        fFps = nFrames / fElapsed;
        nFrames = 0;
        start = now;
    }

    return fFps;
}

// Both in the 640x480 space, and only from onOverlayEvent.
export float HudTextWidth(const char* szText, float fSize)
{
    const auto pTextWidth = *reinterpret_cast<TextWidth_t*>(g.nDrawText - 2 * sizeof(uintptr_t));
    return static_cast<float>(pTextWidth(szText, nFontNormal, fSize / fScaleUnit, 0.0f, 0));
}

// The text's top left at x, y.
export void DrawHudText(const char* szText, float fX, float fY, float fSize, const float* pColor)
{
    const auto pDrawText = *reinterpret_cast<DrawText_t*>(g.nDrawText);
    pDrawText(fX, fY + fSize, nFontNormal, fSize / fScaleUnit, pColor, szText, 0.0f, 0, 0);
}

// CoD SP plays the Berlin letter as a full-screen RoQ outside cgame.
// Follow the active movie clock so skipping it also removes the captions.
static const char* LetterString(const char* key)
{
    const uintptr_t lookup = 0x004A1300;
    const char* text = nullptr;
    __asm {
        push 0
        mov edx, key
        call lookup
        add esp, 4
        mov text, eax
    }
    return text;
}

static void DrawBerlinLetter()
{
    if (IsUnitedOffensive() || IsMultiplayer()) return;
    static const bool supported =
        Matches(0x407AA1, "\xA1\x60\x92\x43\x01\x83\xC4\x04\x83\xF8\x03", 11) &&
        Matches(0x407170, "\x39\x96\xF4\xA5\x86\x00", 6) &&
        Matches(0x4A1315, "\x83\xEC\x20\x53\x56\x33\xDB\x8B\xC2\x57", 10);
    if (!supported || *reinterpret_cast<const int*>(0x1439260) != 3) return;
    const auto slot = *reinterpret_cast<const unsigned*>(0x56EE48);
    if (slot >= 16) return;
    const auto offset = slot * 0x1D0;
    const auto name = reinterpret_cast<const char*>(0x86A4A8 + offset);
    if (_strnicmp(name,"video/cod_end.roq",18) && _strnicmp(name,"cod_end.roq",12)) return;
    const auto fps = *reinterpret_cast<const int*>(0x86A664 + offset);
    const auto frame = *reinterpret_cast<const int*>(0x86A5F4 + offset);
    if (fps <= 0 || frame < 0) return;
    const float seconds = float(frame) / fps;
    // Seconds on the original RoQ clock, excluding the capture lead-in.
    struct Cue { float start, end; int block, part; };
    static constexpr Cue cues[] = {
        {1.65f, 9.65f, 0,0}, {11.15f,15.10f,0,1}, {22.0f,25.0f,0,2},
        {25.0f,29.0f,1,0}, {29.55f,33.75f,1,1}, {35.55f,42.60f,1,2},
        {42.95f,49.60f,2,0}, {49.60f,53.35f,2,1}
    };
    static constexpr const char* keys[] = {
        "SUBTITLE_END_MOVIE_1","SUBTITLE_END_MOVIE_2","SUBTITLE_END_MOVIE_3"
    };
    const Cue* cue = nullptr;
    for (const auto& candidate : cues)
        if (seconds >= candidate.start && seconds < candidate.end) {
            cue = &candidate;
            break;
        }
    if (!cue) return;
    const auto key = keys[cue->block];
    // The UI syscall trampoline has no current VM during cinematics.
    // Read the engine cvar as Cvar_VariableValue does, without a UI call.
    using FindCvar = uintptr_t(__cdecl*)(const char*);
    if (!Matches(0x431920,"\x56\x57\x8B\x7C\x24\x0C\x8B\xC7",8) ||
        !Matches(0x4321C4,"\xD9\x40\x1C\xC3",4)) return;
    const auto subtitles = reinterpret_cast<FindCvar>(0x431920)("cg_subtitles");
    if (!subtitles || *reinterpret_cast<const float*>(subtitles+0x1C) == 0.0f) return;
    const auto text = LetterString(key);
    if (!text || !*text || !std::strcmp(text,key)) return;

    // Use the installed translation. Keep the whole block if its
    // punctuation differs, so no words disappear in other languages.
    std::string caption(text);
    std::vector<std::string> parts;
    size_t begin = 0;
    for (size_t i=0; i<caption.size(); ++i) {
        if (caption[i] != '.') continue;
        while (i+1 < caption.size() && caption[i+1] == '.') ++i;
        if (i+1 < caption.size() && caption[i+1] != ' ') continue;
        parts.push_back(caption.substr(begin,i+1-begin));
        begin = i+1;
    }
    if (caption.find_first_not_of(" \t\r\n",begin) != std::string::npos)
        parts.push_back(caption.substr(begin));
    if (parts.size() == (cue->block == 2 ? 2u : 3u))
        caption = parts[cue->part];

    constexpr float size = 15.0f;
    std::vector<std::string> lines;
    std::string line;
    for (std::string words(caption); !words.empty();) {
        auto split = words.find_first_of(" \r\n\t");
        auto word = words.substr(0,split);
        words.erase(0,split == std::string::npos ? words.size() : split+1);
        if (word.empty()) continue;
        if (!line.empty() && HudTextWidth((line+" "+word).c_str(),size)>465.0f) {
            lines.push_back(line);
            line.clear();
        }
        if (!line.empty()) line += ' ';
        line += word;
    }
    if (!line.empty()) lines.push_back(line);
    float y = 455.0f - 17.0f * lines.size();
    for (const auto& row : lines) {
        float x = 320.0f - HudTextWidth(row.c_str(),size)*0.5f;
        DrawHudText(row.c_str(),x+1,y+1,size,aBlack);
        DrawHudText(row.c_str(),x,y,size,aWhite);
        y += 17;
    }
}

static void DrawCounter(float fFps)
{
    char szText[32];
    std::snprintf(szText, sizeof(szText), "FPS: %.1f", fFps);

    const auto fX = HudScreenLeft() + fMargin;
    DrawHudText(szText, fX + 1.0f, fMargin + 1.0f, fCounterSize, aBlack);
    DrawHudText(szText, fX, fMargin, fCounterSize, aWhite);
}

static void EndFrame_Hook(SafetyHookContext&)
{
    const auto fFps = FrameRate();
    const auto bRenderer = *reinterpret_cast<uintptr_t*>(g.nDrawText) != 0;
    const auto bUiLoaded = *reinterpret_cast<uintptr_t*>(g.nUiModule) != 0;
    if (!bRenderer || !bUiLoaded)
        return;

    DrawBerlinLetter();
    if (PavlovFixSettings.GetInt(PREF_FPSCOUNTER))
        DrawCounter(fFps);

    PavlovFix::onOverlayEvent().executeAll();
    using namespace UOTrace;
    if(active) hud=clockQ();

}

static void HookEndFrame()
{
    if (!WaitForCode(g.nEndFrame, g.bEndFrame))
        return LogWarn("FpsCounter: end frame call not found, counter off");

    EndFrameHook = safetyhook::create_mid(reinterpret_cast<void*>(g.nEndFrame), EndFrame_Hook);
}

class FpsCounter
{
public:
    FpsCounter()
    {
        PavlovFix::onInitEvent() += []()
        {
            std::thread(HookEndFrame).detach();
        };
    }
} FpsCounter;
