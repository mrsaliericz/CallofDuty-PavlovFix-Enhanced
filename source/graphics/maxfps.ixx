module;

#include <common.hxx>
#include <atomic>
#include <cstdio>
#include <cstring>

export module maxfps;

import common;

import settings;
import logging;

// com_maxfps cvar, +20h integer. Com_Frame waits whole milliseconds (144 gives 166), so it is zeroed
// and QPC limits instead.
// WinMain's call into Com_Frame is the hook site.
struct GameAddresses
{
    uintptr_t nComMaxFps;
    uintptr_t nComFrameCall;
    uint8_t bComFrameCall[5];
};

static constexpr GameAddresses kBase{ 0x014E55C8, 0x00452F06, { 0xE8, 0x85, 0xD7, 0xFD, 0xFF } };
static constexpr GameAddresses kUO{ 0x048070A8, 0x004551F1, { 0xE8, 0x1A, 0xD3, 0xFD, 0xFF } };
static constexpr GameAddresses kBaseMP{ 0x01912ACC, 0x00469692, { 0xE8, 0x39, 0x0D, 0xFD, 0xFF } };
static constexpr GameAddresses kUOMP{ 0x0492908C, 0x0046C79F, { 0xE8, 0xDC, 0xFD, 0xFC, 0xFF } };

static const auto& g = ForGame(kBase, kUO, kBaseMP, kUOMP);

static constexpr size_t nCvarInteger = 0x20;

enum MaxFrameRateSetting
{
    MAXFPS_UNLOCKED = 0,
    MAXFPS_DISPLAY = 1,
};

using fnComFrame = void(__cdecl*)();

static fnComFrame ComFrame{};
static std::atomic<int32_t> nSetting{};
static std::atomic<bool> bDirty{ true };
static int64_t nPeriod = 0;
static int64_t nDeadline = 0;
static LARGE_INTEGER nFreq{};
static HANDLE hTimer{};

static int32_t DisplayRefreshRate()
{
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);

    // 0 and 1 mean the driver default.
    if (!EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode) || mode.dmDisplayFrequency <= 1)
        return 60;

    return static_cast<int32_t>(mode.dmDisplayFrequency);
}

static void Resolve()
{
    const int32_t nFps = nSetting == MAXFPS_DISPLAY ? DisplayRefreshRate() : nSetting.load();
    LogInfo("Frame limit {} FPS",nFps);
    nPeriod = nFps > 0 ? nFreq.QuadPart / nFps : 0;
}

static void WaitForDeadline()
{
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);

    // Anchor each interval to the actual start of the preceding frame.
    // Once that frame consumes the budget there is no time left to wait.
    if (nPeriod <= 0 || !nDeadline || now.QuadPart - nDeadline >= nPeriod)
    {
        nDeadline = now.QuadPart;
        return;
    }
    const auto target = nDeadline + nPeriod;

    for (;;)
    {
        QueryPerformanceCounter(&now);
        const auto nLeft = target - now.QuadPart;
        if (nLeft <= 0)
            break;

        if (hTimer && nLeft > nFreq.QuadPart / 500)
        {
            LARGE_INTEGER due{};
            due.QuadPart = -((nLeft - nFreq.QuadPart / 500) * 10000000 / nFreq.QuadPart);
            SetWaitableTimer(hTimer, &due, 0, nullptr, nullptr, FALSE);
            WaitForSingleObject(hTimer, INFINITE);
        }
        else
            YieldProcessor();
    }
    nDeadline = now.QuadPart;
}

namespace capture {
using namespace UOTrace;
struct Row { double t, frame, wait, work, swap, shadow, sheen, assist, cpu, process; unsigned casters, passes; int gpu; double serverAt,drawAt,endAt,hudAt,presentMs,readMs,postMs,sunMs; unsigned models,surfaces,reads,direct; };
static Row rows[8192];
static int count=0, gpu=-1;
static long long start, last, cpuStart, procStart, nextGPU;
static void* device=nullptr;
struct Load { unsigned gpu,memory; };
static int (__cdecl *util)(void*,Load*)=nullptr;
static void setupGPU(){
    static auto dll=LoadLibraryExW(L"nvml.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll || device) return;
    auto init=reinterpret_cast<int(__cdecl*)()>(GetProcAddress(dll,"nvmlInit_v2"));
    auto get=reinterpret_cast<int(__cdecl*)(unsigned,void**)>(GetProcAddress(dll,"nvmlDeviceGetHandleByIndex_v2"));
    util=reinterpret_cast<decltype(util)>(GetProcAddress(dll,"nvmlDeviceGetUtilizationRates"));
    if(init && get && util && init()==0 && get(0,&device)!=0) device=nullptr;
}
static long long cpuTime(bool thread){
    FILETIME a{},b{},k{},u{};
    if(thread) GetThreadTimes(GetCurrentThread(),&a,&b,&k,&u);
    else GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
    return (static_cast<long long>(k.dwHighDateTime)+u.dwHighDateTime)*4294967296LL+k.dwLowDateTime+static_cast<long long>(u.dwLowDateTime);
}
static void beginFrame(){
    static bool held=false;
    const bool key=(GetAsyncKeyState(VK_F8)&0x8000)!=0;
    DWORD pid=0;
    if(key && !held && (GetAsyncKeyState(VK_SHIFT)&0x8000) && !active && GetWindowThreadProcessId(GetForegroundWindow(),&pid) && pid==GetCurrentProcessId()){
        setupGPU();
        LogInfo("Shift+F8: recording performance for 10 seconds");
        count=0; cpuStart=cpuTime(true); procStart=cpuTime(false);
        until=GetTickCount64()+10000; saved=false; start=last=nextGPU=clockQ(); active=true;
    }
    held=key;
    if(!active) return;
    server=first=lastDraw=hud=present=read=post=sun=0; models=surfaces=reads=direct=0;
    swapTicks=shadowTicks=glossTicks=aiTicks=0; casters=glossPasses=0;
    if(device && last>=nextGPU){
        Load v{};
        gpu=util(device,&v)==0 ? int(v.gpu) : -1;
        nextGPU=last+nFreq.QuadPart/4;
    }
}
static void finish(long long before,long long after){
    const auto now=clockQ();
    const double ms=1000.0/nFreq.QuadPart;
    rows[count++]={(now-start)*ms,(now-last)*ms,(after-before)*ms,(now-after)*ms,swapTicks*ms,shadowTicks*ms,glossTicks*ms,aiTicks*ms,(cpuTime(true)-cpuStart)/10000.,(cpuTime(false)-procStart)/10000.,casters,glossPasses,gpu};
    auto& row=rows[count-1];
    const auto stamp=[&](long long t){return t>=after ? (t-after)*ms : -1.;};
    row.serverAt=stamp(server); row.drawAt=stamp(first); row.endAt=stamp(lastDraw); row.hudAt=stamp(hud);
    row.presentMs=present*ms; row.readMs=read*ms; row.postMs=post*ms; row.sunMs=sun*ms;
    row.models=models; row.surfaces=surfaces; row.reads=reads; row.direct=direct;
    last=now;
    if(now-start<10*nFreq.QuadPart && count<8192) return;
    active=false; result=1000.*count/((now-start)*ms); until=GetTickCount64()+6500;
    SYSTEMTIME t; GetLocalTime(&t);
    char file[128];
    sprintf_s(file,"plugins\\UO-F8-%04u%02u%02u-%02u%02u%02u.csv",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
    FILE* f=nullptr;
    if(fopen_s(&f,file,"wb") || !f) { LogWarn("F8 CSV write failed"); return; }
    fprintf(f,"elapsed_ms;frame_ms;limiter_ms;engine_ms;swap_ms;shadows_ms;sheen_ms;assist_ms;main_cpu_total_ms;process_cpu_total_ms;casters;sheen_passes;gpu_pct;server_end_at;first_surface_at;last_draw_at;hud_at;present_ms;read_ms;post_ms;sun_ms;models;surfaces;reads;direct\n");
    for(int i=0;i<count;i++){
        auto& r=rows[i];
        fprintf(f,"%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.3f;%.3f;%u;%u;%d;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%u;%u;%u;%u\n",r.t,r.frame,r.wait,r.work,r.swap,r.shadow,r.sheen,r.assist,r.cpu,r.process,r.casters,r.passes,r.gpu,r.serverAt,r.drawAt,r.endAt,r.hudAt,r.presentMs,r.readMs,r.postMs,r.sunMs,r.models,r.surfaces,r.reads,r.direct);
    }
    saved=fclose(f)==0;
    LogInfo("F8 performance CSV saved");
}
}
static void __cdecl ComFrame_Hook()
{
    if(!IsMultiplayer()) capture::beginFrame();
    const auto beforeLimit=UOTrace::active ? UOTrace::clockQ() : 0;
    if (bDirty.exchange(false))
        Resolve();

    if (nSetting != MAXFPS_UNLOCKED)
    {
        if (const auto pCvar = *reinterpret_cast<uint8_t**>(g.nComMaxFps))
            *reinterpret_cast<int32_t*>(pCvar + nCvarInteger) = 0;

        WaitForDeadline();
    }

    const auto afterLimit=UOTrace::active ? UOTrace::clockQ() : 0;
    ComFrame();
    if(UOTrace::active) capture::finish(beforeLimit,afterLimit);
}

static void HookComFrame()
{
    if (!WaitForCode(g.nComFrameCall, g.bComFrameCall))
        return LogWarn("MaxFrameRate: Com_Frame call not found, limiter off");

    ComFrame = reinterpret_cast<fnComFrame>(injector::GetBranchDestination(g.nComFrameCall).as_int());
    injector::MakeCALL(g.nComFrameCall, ComFrame_Hook, true);
}

class MaxFrameRate
{
public:
    MaxFrameRate()
    {
        PavlovFix::onInitEvent() += []()
        {
            QueryPerformanceFrequency(&nFreq);
            hTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);

            ApplyAndWatch([]()
            {
                nSetting = PavlovFixSettings.GetInt(PREF_MAXFRAMERATE);
                bDirty = true;
            });

            std::thread(HookComFrame).detach();
        };
    }
} MaxFrameRate;
