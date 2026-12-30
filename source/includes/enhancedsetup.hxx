#pragma once

// Called only by the bundled loader's InitializeASI export, before the game
// scans its archives. Never create or wait for a child from DllMain.
static void PrepareEnhanced(const std::wstring& root)
{
    const auto setup = root + L"PavlovSetup.exe";
    const auto uo = GetFileAttributesW((root + L"uo").c_str());
    const auto stamp = root + ((uo != INVALID_FILE_ATTRIBUTES && (uo & FILE_ATTRIBUTE_DIRECTORY))
        ? L"plugins\\Enhanced-1.2.1-uo.done" : L"plugins\\Enhanced-1.2.1-main.done");
    if (GetFileAttributesW(setup.c_str()) == INVALID_FILE_ATTRIBUTES ||
        GetFileAttributesW(stamp.c_str()) != INVALID_FILE_ATTRIBUTES) return;

    std::wstring args = L"\"" + setup + L"\" --startup " + std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW startup{sizeof(STARTUPINFOW)};
    PROCESS_INFORMATION process{};
    DWORD result = 1;
    if (CreateProcessW(setup.c_str(), args.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE,
                       nullptr, root.c_str(), &startup, &process))
    {
        CloseHandle(process.hThread);
        WaitForSingleObject(process.hProcess, INFINITE);
        GetExitCodeProcess(process.hProcess, &result);
        CloseHandle(process.hProcess);
    }
    if (result != 0)
        MessageBoxW(nullptr, L"Could not finish preparing local assets. Close both games and run PavlovSetup.exe in the game folder. See plugins\\Enhanced-setup.log for details.",
            L"Pavlov Fix Enhanced", MB_OK | MB_ICONWARNING);
}
