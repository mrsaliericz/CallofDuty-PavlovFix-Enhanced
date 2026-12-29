#pragma once
// Called once during ASI initialization, before CoD scans the game directories.
// Never replace a file or move packs that belong to other mods.
static bool SetHudPacks(const std::wstring& root, bool enabled)
{
    std::wstring from[6], to[6];
    int count = 0;
    for (auto dir : {L"main\\", L"uo\\"}) {
        for (auto pack : {L"zzz_PavlovHUD4K.pk3", L"zzz_PavlovMeters4K.pk3", L"zzz_PavlovDetails4K.pk3"}) {
            const auto active = root + dir + pack;
            const auto inactive = active + L".off";
            const auto& src = enabled ? inactive : active;
            const auto& dst = enabled ? active : inactive;
            DWORD attr = GetFileAttributesW(src.c_str());
            if (attr == INVALID_FILE_ATTRIBUTES) continue;
            if ((attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                GetFileAttributesW(dst.c_str()) != INVALID_FILE_ATTRIBUTES) return false;
            from[count] = src;
            to[count++] = dst;
        }
    }
    for (int i = 0; i < count; ++i) {
        if (MoveFileW(from[i].c_str(), to[i].c_str())) continue;
        for (int j = i - 1; j >= 0; --j) MoveFileW(to[j].c_str(), from[j].c_str());
        return false;
    }
    return true;
}
