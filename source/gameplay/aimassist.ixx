module;

#include <common.hxx>
#include <array>
#include <initializer_list>
#include <atomic>
#include <cfloat>
#include <cstring>
#include <string_view>
#include <optional>
#include <vector>

export module aimassist;

import common;
import fov;
import logging;
import settings;

// The Xbox 360 Call of Duty 2's aim assist (COD2default.xex 0x82472108), rebuilt on this game's data:
// slowdown over a target, lock on that follows a moving one, auto aim on aiming down the sight and
// strafe compensation. The numbers are its shipped defaults.
namespace cgame
{
    constexpr size_t nRefdefFovX    = 0x10;
    constexpr size_t nRefdefFovY    = 0x14;
    constexpr size_t nRefdefOrigin  = 0x18;
    constexpr size_t nRefdefAxis    = 0x24;

    constexpr size_t nPsVelocity    = 0x20;
    constexpr size_t nWeaponName    = 0x04;
}

namespace engine
{
    constexpr int32_t nBoxTrace = 0x27;
    constexpr int32_t nMaskSolid = 1;
}

// Single player runs the server in the same process, so the only place that knows who is on which
// side is readable here. Live AI keep a sentient record; it is freed the moment they die, and the
// pool is 36 slots, so walking it beats scanning two thousand entities.
namespace game
{
    constexpr size_t nEntityType   = 0x000;
    constexpr size_t nEntityNumber = 0x006;

    constexpr size_t nSentientEntity = 0x00;
    constexpr size_t nSentientTeam   = 0x04;
    constexpr int32_t nSentientCount = 36;

    constexpr uint8_t nTypeActor = 11;

    // Trap that finds a bone by name, negative when the model has none.
    constexpr int32_t nFindBone = 0x83;

    // currentAngles follows currentOrigin.
    constexpr size_t nOriginToAngles = 0x0C;

    // Axis and allies are hostile to each other, neutral to nobody, which is the table the AI's own
    // enemy search uses.
    constexpr int32_t aEnemyOf[] = { 0, 2, 1, 0, 0 };
}

// Everything United Offensive moved. Its gentity is eight bytes bigger than the base game's, so
// most of the entity fields shift, and its globals sit at their own addresses.
struct GameAddresses
{
    uintptr_t nRefdef;
    uintptr_t nPlayerState;
    size_t nPsAds;

    // playerState entity flags, weapon, weapon state, ammo and clips, then the weapon defs and the two
    // indexes a def has into the ammo arrays.
    size_t nPsFlags;
    size_t nPsWeapon;
    size_t nPsWeaponState;
    size_t nPsAmmo;
    size_t nPsClip;
    uintptr_t nWeaponDefs;
    size_t nWeaponAmmo;
    size_t nWeaponClip;
    uint32_t nTurretFlags;
    uint32_t nVehicleFlag;

    // CL_CgameSystemCalls takes one pointer to an argument array. The pointer cgame itself holds
    // goes through the vm wrapper instead, which needs a vm to be running and faults without one.
    uintptr_t nSystemCalls;

    // The end of the server's G_RunFrame call, where this frame's skeletons are still in memory. Traps made
    // from the game dll go to whichever vm is current.
    uintptr_t nServerFrameEnd;
    uint8_t bServerFrameEnd[5];
    uintptr_t nCurrentVm;
    uintptr_t nGameVm;

    // In the game dll, its trap pointer and G_DObjGetWorldBoneIndexMatrix.
    uintptr_t nGameSystemCall;
    uintptr_t nBoneMatrix;

    uintptr_t nEntities;
    uintptr_t nSentientPool;
    size_t nEntityOrigin;
    size_t nEntitySentient;
    size_t nEntityInuse;
    size_t nEntityTakeDamage;
    size_t nEntityHealth;
    size_t nSentientStride;
    size_t nSentientAlloc;
};

static constexpr GameAddresses kBase
{
    0x00125724, 0x0011E0B4, 0xA8,
    0x70, 0xA0, 0xA4, 0xF4, 0x1F4, 0x000CEB8C, 0x1A0, 0x1A8, 0xC000, 0x20000,
    0x00401A50,
    0x0044CEE9, { 0xA1, 0x38, 0x9E, 0x3F, 0x01 }, 0x013F9DB4, 0x013F9DB8,
    0x000A4834, 0x00045B40,
    0x0012FA80, 0x002DB238, 0x0E0, 0x10C, 0x118, 0x129, 0x1D8, 0x60, 0x5C,
};

static constexpr GameAddresses kUO
{
    0x00275EB0, 0x0026D9E4, 0xD0,
    0x74, 0xC8, 0xCC, 0x11C, 0x31C, 0x0013D478, 0x1E8, 0x1F0, 0x6000, 0x100000,
    0x00401B80,
    0x0044F1F9, { 0xA1, 0x20, 0x07, 0x7C, 0x03 }, 0x037C07AC, 0x037C07A4,
    0x000AB8BC, 0x00049BD0,
    0x001549C0, 0x00307F18, 0x0E4, 0x110, 0x11C, 0x12D, 0x1E0, 0x64, 0x60,
};

// Single player only: in multiplayer the targets would be other people.
static constexpr GameAddresses kNone{};

static const auto& g = ForGame(kBase, kUO, kNone, kNone);

// CoD2's aim_* defaults, regions in 640x480 virtual pixels. None of these has a range: every weapon file
// gives them 50000 units.
static constexpr float fSlowdownWidth = 120.0f;
static constexpr float fSlowdownHeight = 90.0f;
static constexpr float fSlowdownPitch = 0.5f;
static constexpr float fSlowdownYawHip = 0.4f;
static constexpr float fSlowdownYawAds = 0.5f;
static constexpr float fSlowdownLerp = 20.0f;

static constexpr float fLockonWidth = 120.0f;
static constexpr float fLockonHeight = 90.0f;
static constexpr float fLockonStrength = 0.6f;

static constexpr float fAutoAimWidth = 160.0f;
static constexpr float fAutoAimHeight = 120.0f;
static constexpr float fAutoAimLerp = 40.0f;
static constexpr float fAutoAimDone = 0.1f;

static constexpr float fStrafeWidth = 120.0f;
// 90, but the 360 scales it by the screen's width.
static constexpr float fStrafeHeight = 120.0f;
static constexpr float fStrafeStrength = 0.5f;

static constexpr float fHiddenSeconds = 0.4f;
static constexpr float fCloseDistance = 64.0f;
static constexpr float fBodyRadius = 10.0f;
static constexpr float fVelocityLerp = 8.0f;
static constexpr float fTeleport = 64.0f;

// 80 pixels either side of the middle of a 1280x720 screen, for how much of it a target covers.
static constexpr float fCentreX = 80.0f / 1280.0f;
static constexpr float fCentreY = 80.0f / 720.0f;

// How far the box goes over the head bone, and how near the crosshair has to pass a bone to be on it.
static constexpr float fHelmet = 4.0f;
static constexpr float fHitRadius = 6.0f;

// Reloading, which keeps auto aim from starting.
static constexpr int32_t nFirstReloadState = 5;
static constexpr int32_t nLastReloadState = 9;

static constexpr float fPi = 3.14159265f;
static constexpr float fDegToRad = fPi / 180.0f;

// How far each weapon snaps, as the 360 gives the same or the nearest gun. Scoped rifles and grenades never do.
struct AutoAimRange
{
    const char* szWeapon;
    float fRange;
};

static constexpr float fTurretRange = 10000.0f;
static constexpr AutoAimRange aAutoAimRanges[] =
{
    { "bar", 1600 }, { "bar_slow", 1600 }, { "bren", 1600 }, { "dp28", 1600 }, { "enfield", 1600 },
    { "gewehr43", 1600 }, { "kar98k", 1600 }, { "kar98k_pavlovsniper", 1600 }, { "m1carbine", 1600 },
    { "m1carbine_medic", 1600 }, { "m1garand", 1600 }, { "mg30cal", 1600 }, { "mg34", 1600 },
    { "mosin_nagant", 1600 }, { "mp44", 1600 }, { "mp44_semi", 1600 }, { "svt40", 1600 },
    { "mp40", 1200 }, { "ppsh", 1200 }, { "ppsh_semi", 1200 }, { "sten", 1200 }, { "sten_engineer", 1200 },
    { "sten_silenced", 1200 }, { "thompson", 1200 }, { "thompson_semi", 1200 },
    { "bazooka", 1000 }, { "panzerfaust", 1000 }, { "panzerschreck", 1000 },
    { "colt", 500 }, { "luger", 500 }, { "tt33", 500 }, { "webley", 500 },
};

export struct AimAssist
{
    float fPitchScale = 1.0f;
    float fYawScale = 1.0f;
    float fYawAdjust = 0.0f;   // degrees per second
    float fPitchSnap = 0.0f;   // degrees this frame
    float fYawSnap = 0.0f;
};

static AimAssist Result;
static std::atomic<int> aimMode{1}; // 0 off, 1 normal, 2 sights only
static SafetyHookMid ServerFrameEndHook{};

using fnSystemCalls = int32_t(__cdecl*)(int32_t*);

struct Vec3 { float x, y, z; };

static Vec3 Add(const Vec3& a, const Vec3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static Vec3 Sub(const Vec3& a, const Vec3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static Vec3 Scale(const Vec3& a, float f) { return { a.x * f, a.y * f, a.z * f }; }
static float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float Length(const Vec3& a) { return std::sqrt(Dot(a, a)); }

// The part of the screen a target covers, -1 to 1 from edge to edge.
struct ScreenRect
{
    float fMinX, fMinY, fMaxX, fMaxY;
};

// An enemy as the last server frame left it, empty when its slot in the sentient pool has none.
struct Enemy
{
    const uint8_t* pEntity = nullptr;
    Vec3 vOrigin{};
    float fYaw = 0.0f;
    Vec3 vHead{};
    Vec3 vNeck{};
    Vec3 vChest{};
};

struct Target
{
    const Enemy* pEnemy;
    bool bVisible;
    float fDistance;
    Vec3 vVelocity;
    ScreenRect rect;
    float fCentreArea;
    float fCrosshairDistance;
};

static uintptr_t CgameBase()
{
    return reinterpret_cast<uintptr_t>(GetModuleHandleW(CgameDll()));
}

// World only trace. Fraction lands at the front of trace_t.
static float ClearFraction(const Vec3& vStart, const Vec3& vEnd, int32_t mask = engine::nMaskSolid, uint32_t* surface = nullptr)
{
    float aTrace[12]{};
    Vec3 vZero{};

    const int32_t aArgs[] =
    {
        engine::nBoxTrace,
        reinterpret_cast<int32_t>(aTrace),
        reinterpret_cast<int32_t>(&vStart),
        reinterpret_cast<int32_t>(&vEnd),
        reinterpret_cast<int32_t>(&vZero),
        reinterpret_cast<int32_t>(&vZero),
        0,
        mask,
    };

    reinterpret_cast<fnSystemCalls>(g.nSystemCalls)(const_cast<int32_t*>(aArgs));
    if (surface) std::memcpy(surface, &aTrace[7], sizeof(*surface));
    return aTrace[0];
}

// Player movement stores the last ladder contact normal next to groundEntityNum.
// Probe across that face at body height, including player clip brushes.
export float LadderStrafe(float input)
{
    const auto base = CgameBase();
    if (!base || IsMultiplayer() || std::abs(input) < 0.18f) return 0.f;
    const auto ps = base + g.nPlayerState;
    const auto origin = *reinterpret_cast<const Vec3*>(ps + 0x14);
    const auto normal = *reinterpret_cast<const Vec3*>(ps + (IsUnitedOffensive() ? 0x5C : 0x58));
    const float horizontal = std::hypot(normal.x, normal.y);
    if (!(horizontal > 0.8f && horizontal < 1.1f)) return 0.f;
    const Vec3 outward{normal.x / horizontal, normal.y / horizontal, 0.f};
    const Vec3 right{-outward.y, outward.x, 0.f};
    const float direction = input < 0.f ? -1.f : 1.f;
    const auto supported = [&](float side) {
        for (float height : {20.f, 8.f, 38.f})
        {
            auto start = Add(origin, Scale(right, direction * side));
            start.z += height;
            uint32_t flags = 0;
            const auto fraction = ClearFraction(start, Sub(start, Scale(outward, 32.f)), 0x281C011, &flags);
            if (fraction < 1.f && (flags & 0x8)) return true;
        }
        return false;
    };

    // Allow recovery even when the player's centre is just outside the face.
    // Slow down near the edge to leave room for lateral momentum.
    if (!supported(8.f))
        return !supported(0.f) && supported(14.f) ? input * 0.35f : 0.f;
    return input * (supported(14.f) ? 0.55f : 0.25f);
}

static bool IsClear(const Vec3& vStart, const Vec3& vEnd)
{
    return ClearFraction(vStart, vEnd) > 0.99f;
}

// The player's eye this frame, with the tangent of half the fov on each axis.
struct View
{
    Vec3 vOrigin;
    Vec3 vForward;
    Vec3 vLeft;
    Vec3 vUp;
    float fTanHalfX;
    float fTanHalfY;
};

static View ReadView(uintptr_t nRefdef)
{
    const auto pAxis = reinterpret_cast<Vec3*>(nRefdef + cgame::nRefdefAxis);
    const auto fFovX = *reinterpret_cast<float*>(nRefdef + cgame::nRefdefFovX);
    const auto fFovY = *reinterpret_cast<float*>(nRefdef + cgame::nRefdefFovY);

    View view{};
    view.vOrigin = *reinterpret_cast<Vec3*>(nRefdef + cgame::nRefdefOrigin);
    view.vForward = pAxis[0];
    view.vLeft = pAxis[1];
    view.vUp = pAxis[2];
    view.fTanHalfX = std::tan(fFovX * 0.5f * fDegToRad);
    view.fTanHalfY = std::tan(fFovY * 0.5f * fDegToRad);
    return view;
}

static bool InRegion(const ScreenRect& rect, float fHalfX, float fHalfY)
{
    return rect.fMinX <= fHalfX && rect.fMaxX >= -fHalfX && rect.fMinY <= fHalfY && rect.fMaxY >= -fHalfY;
}

static bool InVirtualRegion(const Target& target, float fWidth, float fHeight, float fGrow = 1.0f)
{
    return InRegion(target.rect, fWidth / 640.0f * fGrow, fHeight / 480.0f * fGrow);
}

// What is left of a target between frames, by its place in the sentient pool.
struct TargetMemory
{
    const uint8_t* pEntity = nullptr;
    double fLastSeen = 0.0;
    Vec3 vOrigin{};
    Vec3 vVelocity{};
};

static std::array<Enemy, game::nSentientCount> aEnemies{};
static std::array<TargetMemory, game::nSentientCount> aMemory{};
static std::vector<Target> Targets;
static double fClock = 0.0;

// The player's weapon and how far it is raised.
struct Player
{
    uintptr_t nState;
    const uint8_t* pWeapon;
    float fAds;
    bool bTurret;
    bool bMounted;
};

static Player ReadPlayer(uintptr_t nCgame)
{
    Player player{};
    player.nState = nCgame + g.nPlayerState;
    player.fAds = std::clamp(*reinterpret_cast<float*>(player.nState + g.nPsAds), 0.0f, 1.0f);

    const auto nFlags = *reinterpret_cast<uint32_t*>(player.nState + g.nPsFlags);
    player.bTurret = (nFlags & g.nTurretFlags) != 0;
    player.bMounted = player.bTurret || (nFlags & g.nVehicleFlag) != 0;

    const auto nWeapon = *reinterpret_cast<int32_t*>(player.nState + g.nPsWeapon);
    const auto ppWeapons = *reinterpret_cast<const uint8_t* const**>(nCgame + g.nWeaponDefs);
    player.pWeapon = ppWeapons && nWeapon > 0 ? ppWeapons[nWeapon] : nullptr;
    return player;
}

static std::string_view MapLeaf(std::string_view map)
{
    const auto sep=map.find_last_of("/\\");
    if(sep!=std::string_view::npos) map.remove_prefix(sep+1);
    if(map.size()>=4 && !_strnicmp(map.data()+map.size()-4,".bsp",4))map.remove_suffix(4);
    return map;
}

// Mission spawners pass their targetname to spawnVehicle. Scope the names
// to their own map: auto-generated IDs are reused by unrelated entities.
enum class ArmorMap { None, Country, Town, Kursk };
static ArmorMap armorMap = ArmorMap::None;
static ArmorMap TankMission(std::string_view map)
{
    map = MapLeaf(map);
    if (map.size() == 16 && !_strnicmp(map.data(), "tankdrivecountry", map.size())) return ArmorMap::Country;
    if (map.size() == 13 && !_strnicmp(map.data(), "tankdrivetown", map.size())) return ArmorMap::Town;
    if (map.size() == 5 && !_strnicmp(map.data(), "kursk", map.size())) return ArmorMap::Kursk;
    return ArmorMap::None;
}

static bool EnemyArmor(const char* name)
{
    auto matches = [name](std::initializer_list<const char*> names) {
        for (auto id : names)
            if (!_stricmp(name, id)) return true;
        return false;
    };
    switch (armorMap)
    {
    case ArmorMap::Country:
        return matches({
            "auto1522", "auto1523", "auto1556", "auto1558", "auto1559",
            "auto1560", "auto1561", "auto1562", "auto1563", "auto1564",
            "auto1780", "auto265", "auto267", "auto279", "auto280",
            "auto281", "auto283", "auto284", "auto287", "auto288",
            "auto289",
        });
    case ArmorMap::Town:
        return matches({
            "auto203", "auto204", "auto205", "auto289", "auto290",
            "auto305", "auto328", "auto363", "auto404", "auto441",
            "auto442", "auto452", "auto483",
        });
    case ArmorMap::Kursk:
        return matches({
            "barrier_panzer", "clear_panzer_1", "clear_panzer_2", "clear_panzer_3", "clear_panzer_4",
            "clear_tiger_2", "dkramer1018", "dkramer1019", "dkramer1020", "dkramer1038",
            "dkramer1041", "dkramer1042", "dkramer847", "dkramer848", "dkramer862",
            "dkramer873", "dkramer941", "dkramer942", "duckshoot_tiger_1", "duckshoot_tiger_2",
            "duckshoot_tiger_3", "farmpanzer_1", "farmpanzer_2", "farmpanzer_3", "farmpanzer_4",
            "farmpanzer_5", "stage1_panzer_1", "stage1_panzer_2", "stage1_panzer_3", "stage1_panzer_4",
            "stage3_elefant_1", "stage3_elefant_2", "stage3_elefant_3", "stage3_tiger_1", "stage3_tiger_2",
            "tunnel_elefant",
        });
    default: return false;
    }
}
// Sicily 2 uses the same PT boat class for the escape boat and pursuers.
// Only these eight script_vehicle names have script_team=enemy in the map.
static bool EnemyBoat(std::string_view name)
{
    for (auto id : {"natestah560", "natestah563", "natestah720", "natestah795",
                    "natestah667", "natestah697", "natestah892", "natestah1140"})
        if (name == id) return true;
    return false;
}

static bool boatRide = false;
static bool bomberMap = false;
static bool tankMap = false;
export bool DrivingTank() {return tankMap && !IsMultiplayer();}
export bool FixedGun()
{
    auto base = CgameBase();
    if (!base || IsMultiplayer()) return false;
    const auto flags = *reinterpret_cast<const uint32_t*>(base + g.nPlayerState + g.nPsFlags);
    if (bomberMap)
    {
        if (flags & g.nTurretFlags) return true;
        const auto weapon = ReadPlayer(base).pWeapon;
        const char* name = weapon ? *reinterpret_cast<const char* const*>(weapon + cgame::nWeaponName) : nullptr;
        return name && !_strnicmp(name, "mg_b17_", 7);
    }
    return (flags & g.nTurretFlags) && !(flags & g.nVehicleFlag) && !tankMap;
}

static bool HasAmmo(const Player& player)
{
    if (!player.pWeapon)
        return false;

    const auto nAmmo = *reinterpret_cast<const int32_t*>(player.pWeapon + g.nWeaponAmmo);
    const auto nClip = *reinterpret_cast<const int32_t*>(player.pWeapon + g.nWeaponClip);
    const auto pAmmo = reinterpret_cast<const int32_t*>(player.nState + g.nPsAmmo);
    const auto pClips = reinterpret_cast<const int32_t*>(player.nState + g.nPsClip);
    return pAmmo[nAmmo] + pClips[nClip] != 0;
}

export bool FragEquipped()
{
    auto base = CgameBase();
    if (!base) return false;
    auto p = ReadPlayer(base);
    if (p.bMounted || !p.pWeapon || !HasAmmo(p)) return false;
    auto name = *reinterpret_cast<const char* const*>(p.pWeapon + cgame::nWeaponName);
    return name && (!_stricmp(name,"fraggrenade") || !_stricmp(name,"MK1britishfrag")
        || !_stricmp(name,"RGD-33russianfrag") || !_stricmp(name,"Stielhandgranate"));
}

static float SnapRange(const Player& player)
{
    if (player.bTurret)
        return fTurretRange;

    const auto* szName = player.pWeapon ? *reinterpret_cast<const char* const*>(player.pWeapon + cgame::nWeaponName)
                                        : nullptr;
    for (const auto& range : aAutoAimRanges)
    {
        if (szName && _stricmp(szName, range.szWeapon) == 0)
            return range.fRange;
    }
    return 0.0f;
}

// The team hostile to the player's, 0 when there is none.
static int32_t EnemyTeam(uintptr_t nEntities)
{
    const auto pPlayerSentient = *reinterpret_cast<uint8_t**>(nEntities + g.nEntitySentient);
    if (!pPlayerSentient)
        return 0;

    const auto nPlayerTeam = *reinterpret_cast<int32_t*>(pPlayerSentient + game::nSentientTeam);
    if (nPlayerTeam < 0 || nPlayerTeam >= static_cast<int32_t>(std::size(game::aEnemyOf)))
        return 0;

    return game::aEnemyOf[nPlayerTeam];
}

static bool IsLiveActor(const uint8_t* pEntity)
{
    const bool bInuse = *reinterpret_cast<const uint8_t*>(pEntity + g.nEntityInuse) != 0;
    const bool bTakesDamage = *reinterpret_cast<const uint8_t*>(pEntity + g.nEntityTakeDamage) != 0;
    const bool bActor = *reinterpret_cast<const uint8_t*>(pEntity + game::nEntityType) == game::nTypeActor;
    const bool bAlive = *reinterpret_cast<const int32_t*>(pEntity + g.nEntityHealth) > 0;
    return bInuse && bTakesDamage && bActor && bAlive;
}

// A bone in the world, posed as it is this server frame, so it follows every stance.
static std::optional<Vec3> BonePosition(uintptr_t nGame, const uint8_t* pEntity, const char* szBone)
{
    using fnFindBone = int32_t(__cdecl*)(int32_t, int32_t, const char*);
    using fnBoneMatrix = void(__cdecl*)(const uint8_t*, int32_t, float(*)[4]);

    const auto nNumber = *reinterpret_cast<const uint16_t*>(pEntity + game::nEntityNumber);
    const auto FindBone = *reinterpret_cast<fnFindBone*>(nGame + g.nGameSystemCall);
    const auto nBone = FindBone(game::nFindBone, nNumber, szBone);
    if (nBone < 0)
        return std::nullopt;

    // Three axes, then the position.
    float aMatrix[4][4]{};
    reinterpret_cast<fnBoneMatrix>(nGame + g.nBoneMatrix)(pEntity, nBone, aMatrix);
    return Vec3{ aMatrix[3][0], aMatrix[3][1], aMatrix[3][2] };
}

static Enemy ReadEnemy(uintptr_t nGame, const uint8_t* pSentient, int32_t nEnemyTeam)
{
    if (*reinterpret_cast<const int32_t*>(pSentient + g.nSentientAlloc) < 0)
        return {};
    if (*reinterpret_cast<const int32_t*>(pSentient + game::nSentientTeam) != nEnemyTeam)
        return {};

    const auto pEntity = *reinterpret_cast<uint8_t* const*>(pSentient + game::nSentientEntity);
    if (!pEntity || pEntity == reinterpret_cast<uint8_t*>(nGame + g.nEntities) || !IsLiveActor(pEntity))
        return {};

    const auto vHead = BonePosition(nGame, pEntity, "BIP01 HEAD");
    if (!vHead)
        return {};

    const auto pOrigin = pEntity + g.nEntityOrigin;
    const auto vNeck = BonePosition(nGame, pEntity, "BIP01 NECK").value_or(*vHead);
    const auto vChest = BonePosition(nGame, pEntity, "BIP01 SPINE2").value_or(vNeck);
    return { pEntity, *reinterpret_cast<const Vec3*>(pOrigin),
        reinterpret_cast<const float*>(pOrigin + game::nOriginToAngles)[1], *vHead, vNeck, vChest };
}

// The 360 builds its target list on the server too.
// UO SP. Bomber also uses the BF109 vehicle class for friendly Spitfires.
// Only active attack waves have the exact script targetname "bf".
struct VehicleTarget { int id; Vec3 origin; };
static std::array<VehicleTarget, 64> vehicleTargets;
static size_t vehicleCount = 0;
static int namedVehicles = 0;
static bool lookupReady = false;

static void ReadVehicleTargets(uintptr_t base, bool sicily2)
{
    // Check the script string lookup in each SP game DLL before calling it.
    const bool uo = IsUnitedOffensive();
    constexpr uint8_t uoCode[] = {0x0F,0xB7,0x84,0x02,0x8A,0x01,0,0,0x66,0x85,0xC0,0x74,0x9F,0x50,0xFF,0x15};
    constexpr uint8_t codCode[] = {0x0F,0xB7,0xBF,0x82,0x01,0,0,0x66,0x85,0xFF,0x74,0x0C,0x57,0xFF,0x15};
    const auto slot = base + (uo ? 0x116398 : 0xE9AA0);
    const auto call = base + (uo ? 0x605B2 : 0x6AD9A);
    const auto length = uo ? sizeof uoCode : sizeof codCode;
    if (!Matches(call, uo ? uoCode : codCode, length) ||
        *reinterpret_cast<const uintptr_t*>(call + length) != slot) return;
    using NameFn = const char*(__cdecl*)(unsigned);
    const auto nameOf = *reinterpret_cast<NameFn const*>(slot);
    if (!nameOf) return;
    lookupReady = true;
    for (int i = 1; i < 2046 && vehicleCount < vehicleTargets.size(); ++i)
    {
        const auto ent = reinterpret_cast<const uint8_t*>(base + g.nEntities + i * (uo ? 0x2D0 : 0x2C8));
        if (!ent[g.nEntityInuse]) continue;
        const auto id = *reinterpret_cast<const uint16_t*>(ent + (uo ? 0x18A : 0x182));
        const char* name = id ? nameOf(id) : nullptr;
        if (!name) continue;
        if (sicily2)
        {
            // The mission hides viewboat until the player takes the gun.
            if (std::strcmp(name, "viewboat") == 0)
            {
                boatRide = !(*reinterpret_cast<const uint32_t*>(ent + 0x13C) & 0x400);
                continue;
            }
            if (!EnemyBoat(name)) continue;
        }
        else if (tankMap ? !EnemyArmor(name) : std::strcmp(name, "bf") != 0) continue;
        ++namedVehicles;
        // Bomber controls fighter health via script. Do not require the actor damage flag.
        // _ptboat_gmi signals death at its 2000-point health buffer.
        if (*reinterpret_cast<const int*>(ent + g.nEntityHealth) > (sicily2 ? 2000 : 0) &&
            !(*reinterpret_cast<const uint32_t*>(ent + (uo ? 0x13C : 0x134)) & 0x400))
        {
            auto point = *reinterpret_cast<const Vec3*>(ent + g.nEntityOrigin);
            if (tankMap)
            {
                if (!ent[g.nEntityTakeDamage]) continue;
                point.z += 48.f; // hull above the ground-level vehicle origin
            }
            if (sicily2) point.z += 36.f; // aim above the waterline
            vehicleTargets[vehicleCount++] = {i, point};
        }
    }
}

// Sicily's two interior trigger_use brushes have a 15-degree total arc.
// Adjust only the stock cosine threshold, leaving script gating and reach intact.
static void WidenElevatorArc(uintptr_t base)
{
    const auto triggerUse = *reinterpret_cast<const uint16_t*>(base + 0x1541A8);
    if (!triggerUse) return;
    for (int i = 1; i < 2046; ++i)
    {
        auto ent = reinterpret_cast<uint8_t*>(base + g.nEntities + i * 0x2D0);
        if (!ent[g.nEntityInuse] || *reinterpret_cast<const uint16_t*>(ent + 0x134) != triggerUse) continue;
        const auto pos = *reinterpret_cast<const Vec3*>(ent + g.nEntityOrigin);
        if (pos.x != -9150.f || pos.y != -3616.f || (pos.z != 2741.f && pos.z != 2233.f)) continue;
        auto& threshold = *reinterpret_cast<float*>(ent + 0x70);
        if (std::abs(threshold - std::cos(7.5f * fDegToRad)) < 0.00001f)
        {
            threshold = std::cos(45.f * fDegToRad);
            LogInfo("Sicily elevator: widened trigger {} at z={} to 90 degrees", i, pos.z);
        }
    }
}

static void ServerFrameEnd_Hook(SafetyHookContext&)
{
    UOTrace::Scope timer(UOTrace::aiTicks);
    if(UOTrace::active) UOTrace::server=UOTrace::clockQ();
    aEnemies = {};
    vehicleCount = 0;
    namedVehicles = 0;
    lookupReady = false;
    bomberMap = false;
    boatRide = false;

    const auto nGame = reinterpret_cast<uintptr_t>(GetModuleHandleW(GameDll()));
    if (!nGame)
        return;

    auto& current = *reinterpret_cast<uintptr_t*>(g.nCurrentVm);
    const auto saved = current;
    const auto gameVm = *reinterpret_cast<uintptr_t*>(g.nGameVm);
    if (!gameVm) return;
    current = gameVm;
    const auto map = GameCvarText("mapname");
    current = saved;
    static std::string lastMap;
    if (IsUnitedOffensive() && lastMap != map)
    {
        lastMap = map;
        LogInfo("UO assist: map={} mode={}", map, aimMode.load());
    }
    armorMap = TankMission(map);
    const bool driving = armorMap != ArmorMap::None;
    if (driving != tankMap)
        LogInfo("Controller aim assist: {} on {}",driving?"tank tracking":"normal rules",map);
    tankMap = driving;
    SetTankView(driving);
    const auto leaf = MapLeaf(map);
    if (IsUnitedOffensive() && !IsMultiplayer() && leaf.size() == 7 && !_strnicmp(leaf.data(), "sicily1", 7))
        WidenElevatorArc(nGame);
    if (!aimMode.load() || IsMultiplayer()) return;
    bomberMap = IsUnitedOffensive() && !IsMultiplayer() && leaf.size() == 6 &&
        !_strnicmp(leaf.data(), "bomber", 6);
    const bool sicily2 = IsUnitedOffensive() && leaf.size() == 7 &&
        !_strnicmp(leaf.data(), "sicily2", 7);
    if (bomberMap || tankMap || sicily2)
    {
        current = gameVm;
        ReadVehicleTargets(nGame, sicily2);
        current = saved;
        if (!sicily2 || boatRide) return;
        // On foot, continue collecting infantry targets as usual.
    }
    const auto nEnemyTeam = EnemyTeam(nGame + g.nEntities);
    const auto pPool = *reinterpret_cast<uint8_t**>(nGame + g.nSentientPool);
    if (!nEnemyTeam || !pPool)
        return;

    auto& nCurrentVm = *reinterpret_cast<uintptr_t*>(g.nCurrentVm);
    const auto nPreviousVm = nCurrentVm;
    nCurrentVm = *reinterpret_cast<uintptr_t*>(g.nGameVm);
    for (int32_t i = 0; i < game::nSentientCount; i++)
        aEnemies[i] = ReadEnemy(nGame, pPool + i * g.nSentientStride, nEnemyTeam);
    nCurrentVm = nPreviousVm;
}

// Movement between frames, smoothed: the server moves AI in steps, so the raw difference spikes.
static void UpdateVelocity(TargetMemory& memory, const Vec3& vOrigin, float fDelta)
{
    const auto vStep = Sub(vOrigin, memory.vOrigin);
    memory.vOrigin = vOrigin;
    if (Length(vStep) > fTeleport)
    {
        memory.vVelocity = {};
        return;
    }

    const auto fBlend = (std::min)(fVelocityLerp * fDelta, 1.0f);
    const auto vChange = Sub(Scale(vStep, 1.0f / fDelta), memory.vVelocity);
    memory.vVelocity = Add(memory.vVelocity, Scale(vChange, fBlend));
}

// A target stays one for a moment after it goes out of sight.
static bool Remember(TargetMemory& memory, const Enemy& enemy, bool bVisible, float fDelta)
{
    if (memory.pEntity != enemy.pEntity)
        memory = {};
    if (!memory.pEntity && !bVisible)
        return false;

    if (!memory.pEntity)
    {
        memory.pEntity = enemy.pEntity;
        memory.vOrigin = enemy.vOrigin;
    }
    if (bVisible)
        memory.fLastSeen = fClock;
    if (fClock - memory.fLastSeen > fHiddenSeconds)
    {
        memory = {};
        return false;
    }

    UpdateVelocity(memory, enemy.vOrigin, fDelta);
    return true;
}

// The box round the body, feet to helmet, turned with it. Nothing when it is off screen or reaches behind the eye.
static std::optional<ScreenRect> ScreenBox(const Enemy& enemy, const View& view)
{
    const auto fHeight = enemy.vHead.z - enemy.vOrigin.z + fHelmet;
    const auto fCos = std::cos(enemy.fYaw * fDegToRad) * fBodyRadius;
    const auto fSin = std::sin(enemy.fYaw * fDegToRad) * fBodyRadius;

    ScreenRect rect{ FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX };
    for (int32_t i = 0; i < 8; i++)
    {
        const auto fForward = (i & 1) ? 1.0f : -1.0f;
        const auto fLeft = (i & 2) ? 1.0f : -1.0f;
        const Vec3 vOffset{ fCos * fForward - fSin * fLeft, fSin * fForward + fCos * fLeft, (i & 4) ? fHeight : 0.0f };
        const auto vDelta = Sub(Add(enemy.vOrigin, vOffset), view.vOrigin);
        const auto fAhead = Dot(vDelta, view.vForward);
        if (fAhead <= 0.0f)
            return std::nullopt;

        const auto fX = -Dot(vDelta, view.vLeft) / (fAhead * view.fTanHalfX);
        const auto fY = Dot(vDelta, view.vUp) / (fAhead * view.fTanHalfY);
        rect.fMinX = (std::min)(rect.fMinX, fX);
        rect.fMinY = (std::min)(rect.fMinY, fY);
        rect.fMaxX = (std::max)(rect.fMaxX, fX);
        rect.fMaxY = (std::max)(rect.fMaxY, fY);
    }

    if (!InRegion(rect, 1.0f, 1.0f))
        return std::nullopt;

    return ScreenRect{ (std::max)(rect.fMinX, -1.0f), (std::max)(rect.fMinY, -1.0f),
        (std::min)(rect.fMaxX, 1.0f), (std::min)(rect.fMaxY, 1.0f) };
}

static float CentreArea(const ScreenRect& rect)
{
    const auto fWidth = (std::min)(rect.fMaxX, fCentreX) - (std::max)(rect.fMinX, -fCentreX);
    const auto fHeight = (std::min)(rect.fMaxY, fCentreY) - (std::max)(rect.fMinY, -fCentreY);
    return (std::max)(fWidth, 0.0f) * (std::max)(fHeight, 0.0f);
}

static float CrosshairDistance(const ScreenRect& rect)
{
    const auto fX = (std::min)(std::fabs(rect.fMinX), std::fabs(rect.fMaxX));
    const auto fY = (std::min)(std::fabs(rect.fMinY), std::fabs(rect.fMaxY));
    return fX * fX + fY * fY;
}

// Visible first, then most of the screen's centre covered, then nearest the crosshair, then nearest.
static bool IsBetter(const Target& a, const Target& b)
{
    if (a.bVisible != b.bVisible)
        return a.bVisible;
    if (a.fCentreArea != b.fCentreArea)
        return a.fCentreArea > b.fCentreArea;
    if (a.fCrosshairDistance != b.fCrosshairDistance)
        return a.fCrosshairDistance < b.fCrosshairDistance;
    return a.fDistance < b.fDistance;
}

static void UpdateTargets(const View& view, float fDelta)
{
    Targets.clear();

    for (int32_t i = 0; i < game::nSentientCount; i++)
    {
        const auto& enemy = aEnemies[i];
        const auto vDelta = Sub(enemy.vOrigin, view.vOrigin);
        const auto bBehind = Dot(vDelta, view.vForward) + fBodyRadius < 0.0f;
        if (!enemy.pEntity || bBehind)
        {
            aMemory[i] = {};
            continue;
        }

        const auto bVisible = IsClear(view.vOrigin, enemy.vHead);
        if (!Remember(aMemory[i], enemy, bVisible, fDelta))
            continue;

        if (const auto rect = ScreenBox(enemy, view))
        {
            Targets.push_back({ &enemy, bVisible, Length(vDelta), aMemory[i].vVelocity, *rect, CentreArea(*rect),
                CrosshairDistance(*rect) });
        }
    }

    std::sort(Targets.begin(), Targets.end(), IsBetter);
}

// Steps toward the wanted value, landing on it once a step would pass it.
static float Approach(float fCurrent, float fWanted, float fRate, float fDelta)
{
    const auto fDiff = fWanted - fCurrent;
    const auto fStep = fRate * fDelta * fDiff;
    const auto bStep = std::fabs(fDiff) > 0.001f && std::fabs(fStep) <= std::fabs(fDiff);
    return bStep ? fCurrent + fStep : fWanted;
}

// Eased, so the edge of the region is not a step. An empty gun does not slow down, a mounted one always does.
static void ApplySlowdown(const Target* pBest, const Player& player, float fDelta)
{
    if (!player.bMounted && !HasAmmo(player))
    {
        Result.fPitchScale = Result.fYawScale = 1.0f;
        return;
    }

    const auto bSlow = pBest && InVirtualRegion(*pBest, fSlowdownWidth, fSlowdownHeight);
    const auto fYawSlow = fSlowdownYawHip + (fSlowdownYawAds - fSlowdownYawHip) * player.fAds;

    Result.fPitchScale = Approach(Result.fPitchScale, bSlow ? fSlowdownPitch : 1.0f, fSlowdownLerp, fDelta);
    Result.fYawScale = Approach(Result.fYawScale, bSlow ? fYawSlow : 1.0f, fSlowdownLerp, fDelta);
}

// Degrees a second, to the left, that keep the view on something moving across it.
static float TurnToFollow(const Vec3& vVelocity, const View& view, float fDistance)
{
    return fDistance > 0.0f ? Dot(vVelocity, view.vLeft) / (fDistance * fPi) * 180.0f : 0.0f;
}

// Follows a moving target and cancels the player's own strafing. The 360 only follows while the stick turns,
// here it does at rest too.
static void ApplyDrift(const Target* pBest, const View& view, const Player& player)
{
    if (!pBest)
        return;

    if (InVirtualRegion(*pBest, fLockonWidth, fLockonHeight))
        Result.fYawAdjust += fLockonStrength * TurnToFollow(pBest->vVelocity, view, pBest->fDistance);

    if (InVirtualRegion(*pBest, fStrafeWidth, fStrafeHeight))
    {
        const auto vVelocity = *reinterpret_cast<Vec3*>(player.nState + cgame::nPsVelocity);
        Result.fYawAdjust -= fStrafeStrength * TurnToFollow(vVelocity, view, pBest->fDistance);
    }
}

static float AngleDifference(float fFrom, float fTo)
{
    return std::remainder(fTo - fFrom, 360.0f);
}

// One snap per press of the sight, eased until it lands.
struct AutoAim
{
    bool bPressHandled = false;
    const uint8_t* pEntity = nullptr;
    float fPitch = 0.0f;
    float fYaw = 0.0f;
    float fWantPitch = 0.0f;
    float fWantYaw = 0.0f;
};

static AutoAim Snap;

// From where the view is now to the chest, or the head of someone right in front.
static void AimSnap(const View& view, const Target& target)
{
    const auto& enemy = *target.pEnemy;
    const auto vDelta = Sub(target.fDistance < fCloseDistance ? enemy.vHead : enemy.vChest, view.vOrigin);
    Snap.fPitch = -std::asin(std::clamp(view.vForward.z, -1.0f, 1.0f)) / fDegToRad;
    Snap.fYaw = std::atan2(view.vForward.y, view.vForward.x) / fDegToRad;
    Snap.fWantPitch = -std::atan2(vDelta.z, std::hypot(vDelta.x, vDelta.y)) / fDegToRad;
    Snap.fWantYaw = std::atan2(vDelta.y, vDelta.x) / fDegToRad;
}

// Whether the crosshair is already on the head or upper body.
static bool IsOnCrosshair(const Enemy& enemy, const View& view)
{
    for (const auto& vBone : { enemy.vHead, enemy.vNeck, enemy.vChest })
    {
        const auto vDelta = Sub(vBone, view.vOrigin);
        const auto vOff = Sub(vDelta, Scale(view.vForward, Dot(vDelta, view.vForward)));
        if (Length(vOff) <= fHitRadius && IsClear(view.vOrigin, vBone))
            return true;
    }
    return false;
}

static void StartSnap(const View& view, const Player& player)
{
    Snap.bPressHandled = true;

    const auto nState = *reinterpret_cast<int32_t*>(player.nState + g.nPsWeaponState);
    if (nState >= nFirstReloadState && nState <= nLastReloadState)
        return;

    // Only the first one in reach counts, even when it turns out to be too far off.
    const auto fRange = SnapRange(player);
    const auto it = std::find_if(Targets.begin(), Targets.end(), [&](const Target& target)
    {
        return target.fDistance <= fRange && IsClear(view.vOrigin, target.pEnemy->vNeck);
    });
    if (it == Targets.end() || !InVirtualRegion(*it, fAutoAimWidth, fAutoAimHeight, 1.0f / ViewZoom()) ||
        IsOnCrosshair(*it->pEnemy, view))
        return;

    Snap.pEntity = it->pEnemy->pEntity;
    AimSnap(view, *it);
}

static void ApplySnap(const View& view, const Player& player, bool bSnapPressed, float fDelta)
{
    if (!bSnapPressed)
    {
        Snap = {};
        return;
    }

    if (!Snap.bPressHandled)
        StartSnap(view, player);
    if (!Snap.pEntity)
        return;

    const auto it = std::find_if(Targets.begin(), Targets.end(), [](const Target& target)
    {
        return target.pEnemy->pEntity == Snap.pEntity;
    });
    if (it == Targets.end())
    {
        Snap.pEntity = nullptr;
        return;
    }

    // Until the sight is up it starts over each frame, so neither the stick nor a crouch leaves it off.
    if (player.fAds < 1.0f)
        AimSnap(view, *it);

    const auto fPitchLeft = AngleDifference(Snap.fPitch, Snap.fWantPitch);
    const auto fYawLeft = AngleDifference(Snap.fYaw, Snap.fWantYaw);
    Result.fPitchSnap = Approach(0.0f, fPitchLeft, fAutoAimLerp, fDelta);
    Result.fYawSnap = Approach(0.0f, fYawLeft, fAutoAimLerp, fDelta);
    Snap.fPitch += Result.fPitchSnap;
    Snap.fYaw += Result.fYawSnap;

    // What is left, not the step as on the 360: steps shrink with the frame rate and would end it early.
    if (std::fabs(fPitchLeft) < fAutoAimDone && std::fabs(fYawLeft) <= fAutoAimDone)
        Snap.pEntity = nullptr;
}

// A fixed gun never reaches full ADS. Sample one target and one angular
// correction on the rising edge, independent of recoil and view interpolation.
struct GunNudge {
    float pitch=0,yaw=0,elapsed=0;
    bool held=false;
    void step(float dt){
        if(elapsed>=0.18f)return;
        auto ease=[](float t){return t*t*(3.f-2.f*t);};
        float before=elapsed;
        elapsed=(std::min)(0.18f,elapsed+(std::min)(dt,0.025f));
        float part=ease(elapsed/0.18f)-ease(before/0.18f);
        Result.fPitchSnap=pitch*part;
        Result.fYawSnap=yaw*part;
    }
};
static GunNudge gun;
static void Reset()
{
    Result = {};
    Snap = {};
    aMemory = {};
}

// Acquire once per L2 press, then follow only that vehicle until release or loss.
struct VehicleSnap
{
    // The rendered turret view can lag input by several frames. Integrate
    // commands immediately and let the camera gradually correct any drift.
    struct Axis
    {
        float estimate = 0;
        float follow(float measured, float wanted, float blend, float gain, float limit)
        {
            estimate += AngleDifference(estimate, measured) * blend;
            const float step = std::clamp(AngleDifference(estimate, wanted) * gain, -limit, limit);
            estimate = std::remainder(estimate + step, 360.f);
            return step;
        }
    };
    Axis vertical, horizontal;
    int target = 0;
    float remaining = 0;
    bool held = false;

    Vec3 lastOffset{}, velocity{}, lead{};
    float sampleAge = 0.f;

    Vec3 predict(Vec3 offset, float dt, bool acquiring)
    {
        // Use relative positions, independent of turret rotation. Server samples
        // repeat between ticks, so measure elapsed time between distinct samples.
        sampleAge += dt;
        if (acquiring || sampleAge > 0.18f)
        {
            lastOffset = offset;
            velocity = lead = {};
            sampleAge = 0.f;
            return offset;
        }
        const Vec3 motion = Sub(offset, lastOffset);
        if (Dot(motion, motion) > 0.01f && sampleAge >= 0.01f)
        {
            const Vec3 measured = Scale(motion, 1.f / sampleAge);
            const float mix = 1.f - std::exp(-sampleAge / 0.055f);
            velocity = Add(velocity, Scale(Sub(measured, velocity), mix));
            lastOffset = offset;
            sampleAge = 0.f;
        }

        // All three B-17 guns fire projectiles at 20,000 units/s. Limit
        // extrapolation on turns and keep the correction within 1.5 degrees.
        const float range = Length(offset);
        const Vec3 radial = Scale(offset, 1.f / range);
        const Vec3 lateral = Sub(velocity, Scale(radial, Dot(velocity, radial)));
        const float flight = (std::min)(range / 20000.f, 0.8f);
        const float fade = std::clamp((0.16f - sampleAge) / 0.08f, 0.f, 1.f);
        const float cap = range * std::tan(1.5f * fDegToRad);
        const Vec3 desired = Scale(lateral, fade * (std::min)(flight, cap / (std::max)(Length(lateral), 0.01f)));
        lead = Add(lead, Scale(Sub(desired, lead), 1.f - std::exp(-dt / 0.04f)));
        return Add(offset, lead);
    }

    void step(const View& view, float dt)
    {
        if (held && !target) return;
        const bool acquiring = !held;
        float best = FLT_MAX;
        int selected = 0;
        int onScreen = 0, blocked = 0;
        Vec3 delta{};
        for (size_t i = 0; i < vehicleCount; ++i)
        {
            const auto& vehicle = vehicleTargets[i];
            if (held && vehicle.id != target) continue;
            const auto offset = Sub(vehicle.origin, view.vOrigin);
            const float depth = Dot(offset, view.vForward);
            if (!(depth > 1.f && std::abs(Dot(offset, view.vLeft)) < depth * view.fTanHalfX &&
                std::abs(Dot(offset, view.vUp)) < depth * view.fTanHalfY)) continue;
            ++onScreen;
            const float right = -Dot(offset, view.vLeft);
            const float up = Dot(offset, view.vUp);
            const float angle = std::atan2(std::hypot(right, up), depth) / fDegToRad;
            // Typical Bomber engagements span 6k-30k units. Keep a direct aim
            // unbeatable and cap the advantage of a nearer, off-axis vehicle.
            const float weight = std::clamp((depth - 6000.f) / 24000.f, 0.f, 1.f);
            const float score = angle * (1.f + 0.65f * weight);
            const bool inCone = angle < (tankMap ? 16.f : boatRide ? 20.f : 30.f);
            const float trace = inCone ? ClearFraction(view.vOrigin, vehicle.origin) : -1.f;
            if (!held)
                LogInfo("Vehicle candidate: id={} x={:.3f} y={:.3f} angle={:.2f} depth={:.0f} score={:.3f} trace={:.4f} {}",
                    vehicle.id, right / (depth * view.fTanHalfX), up / (depth * view.fTanHalfY),
                    angle, depth, score, trace, !inCone ? "outside" : trace > 0.99f ? "eligible" : "blocked");
            if (!inCone) continue;
            if (!(trace > 0.99f)) { ++blocked; continue; }
            if (!(score < best)) continue;
            best = score;
            selected = vehicle.id;
            delta = offset;
        }
        if (!held)
        {
            LogInfo("Vehicle: onScreen={} blocked={} target={} distance={:.0f}",
                onScreen, blocked, selected, Length(delta));
            remaining = 0.22f;
        }
        if (held && !selected)
            LogInfo("Vehicle: lost target={} onScreen={} blocked={}", target, onScreen, blocked);
        held = true;
        target = selected;
        if (!target) { remaining = 0; return; }

        if (bomberMap) delta = predict(delta, dt, acquiring);
        const auto pitch = [](Vec3 v) { return -std::atan2(v.z, std::hypot(v.x, v.y)) / fDegToRad; };
        const auto yaw = [](Vec3 v) { return std::atan2(v.y, v.x) / fDegToRad; };
        const float tick = (std::min)(dt, 0.05f);
        const float blend = acquiring ? 1.f : 1.f - std::exp(-tick / 0.16f);
        const float gain = 1.f - std::exp(-tick / 0.030f);
        const float fraction = remaining > tick ? (std::min)(tick / remaining, gain) : gain;
        const float limit = 150.f * (std::min)(tick, 0.025f);
        Result.fPitchSnap = vertical.follow(pitch(view.vForward), pitch(delta), blend, fraction, limit);
        Result.fYawSnap = horizontal.follow(yaw(view.vForward), yaw(delta), blend, fraction, limit);
        remaining = (std::max)(0.f, remaining - tick);
    }
};
static VehicleSnap vehicleSnap;

static void Update(float fDelta, bool bSnapPressed)
{
    Result.fYawAdjust = Result.fPitchSnap = Result.fYawSnap = 0.0f;

    const auto nBase = CgameBase();
    if(!bSnapPressed)gun={};
    const int mode = aimMode.load();
    static bool lastL2 = false;
    if (bSnapPressed && !lastL2 && (tankMap || IsUnitedOffensive()) && nBase && !IsMultiplayer())
    {
        const auto flags = *reinterpret_cast<const uint32_t*>(nBase + g.nPlayerState + g.nPsFlags);
        LogInfo("L2: tank={} bomber={} boat={} mode={} dt={} flags={:x} gun={} lookup={} named={} active={}",
            tankMap, bomberMap, boatRide, mode, fDelta, flags, FixedGun(), lookupReady, namedVehicles, vehicleCount);
    }
    lastL2 = bSnapPressed;
    const bool vehicleAim = tankMap || boatRide || (bomberMap && FixedGun());
    if (vehicleAim && bSnapPressed && fDelta == 0.f && mode)
        return Reset(); // No input time elapsed. Preserve the current L2 selection.
    if (!mode || IsMultiplayer() || !nBase || fDelta <= 0.0f)
    {
        vehicleSnap = {};
        return Reset();
    }
    if (!vehicleAim || !bSnapPressed) vehicleSnap = {};
    if (bomberMap || tankMap || boatRide)
    {
        Reset();
        gun = {};
        if (bSnapPressed && vehicleAim) vehicleSnap.step(ReadView(nBase + g.nRefdef), fDelta);
        return;
    }

    const auto player = ReadPlayer(nBase);
    if(!bSnapPressed || !FixedGun())gun={};
    // A mounted gun never enters ADS. Keep its separate one-shot L2 correction.
    if (mode == 2 && !FixedGun() && !(player.fAds >= 0.999f))
        return Reset();
    if (FixedGun() && !bSnapPressed)
        return Reset();
    if(FixedGun() && gun.held){
        Result={};
        gun.step(fDelta);
        return;
    }
    if (!player.pWeapon && !player.bMounted)
        return Reset();

    fClock += fDelta;
    const auto view = ReadView(nBase + g.nRefdef);
    UpdateTargets(view, fDelta);
    const auto* pBest = Targets.empty() ? nullptr : &Targets.front();

    if(FixedGun()){
        Result={}; Snap={}; gun.held=true;
        StartSnap(view,player);
        if(Snap.pEntity){
            gun.pitch=std::clamp(AngleDifference(Snap.fPitch,Snap.fWantPitch),-4.f,4.f);
            gun.yaw=std::clamp(AngleDifference(Snap.fYaw,Snap.fWantYaw),-6.f,6.f);
        }
        Snap={};
        gun.step(fDelta);
        return;
    }
    ApplySnap(view, player, bSnapPressed, fDelta);
    ApplySlowdown(pBest, player, fDelta);
    if (!FixedGun()) ApplyDrift(pBest, view, player);
}

export const AimAssist& AimAssistFrame(float fDelta, bool bSnapPressed)
{
    UOTrace::Scope timer(UOTrace::aiTicks);
    Update(fDelta, bSnapPressed);
    return Result;
}

class AimAssistSetting
{
public:
    AimAssistSetting()
    {
        PavlovFix::onInitEvent() += []()
        {
            BindInt(aimMode, PREF_AIMASSIST);
            if (IsMultiplayer())
                return;

            std::thread([]()
            {
                if (!WaitForCode(g.nServerFrameEnd, g.bServerFrameEnd))
                    return LogWarn("AimAssist: server frame not found, no aim assist");

                ServerFrameEndHook = safetyhook::create_mid(g.nServerFrameEnd, ServerFrameEnd_Hook);
            }).detach();
        };
    }
} AimAssistSetting;
