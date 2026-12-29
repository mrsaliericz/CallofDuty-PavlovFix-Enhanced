#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <mutex>
#include <string>
#include "includes/hudpacks.hxx"

import common;
import settings;

static void Init()
{
    PavlovFixSettings.ReadIniSettings();
    if (!IsMultiplayer()) {
        wchar_t exe[MAX_PATH]{};
        const auto n = GetModuleFileNameW(nullptr, exe, MAX_PATH);
        if (n && n < MAX_PATH) {
            std::wstring path(exe);
            path.resize(path.find_last_of(L"\\/") + 1);
            if (!path.empty()) SetHudPacks(path, PavlovFixSettings.GetInt(PREF_HUD4K) != 0);
        }
    }
    PavlovFix::onStartupPromptEvent().executeAll();
    PavlovFix::onInitEvent().executeAll();
}

extern "C" void __declspec(dllexport) InitializeASI()
{
    static std::once_flag flag;
    std::call_once(flag, Init);
}

BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID)
{
    // UAL calls InitializeASI itself, other loaders do not.
    if (reason == DLL_PROCESS_ATTACH && !IsUALPresent())
        InitializeASI();

    if (reason == DLL_PROCESS_DETACH)
        PavlovFix::onShutdownEvent().executeAll();

    return TRUE;
}
