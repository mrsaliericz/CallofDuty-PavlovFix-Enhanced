#pragma once
// The borderless window extends one pixel below the monitor to hide the taskbar.
inline int VisibleClientHeight(HWND win, const RECT& r) {
    MONITORINFO m{sizeof(m)};
    if(win && GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&m)
       && r.right==m.rcMonitor.right-m.rcMonitor.left
       && r.bottom==m.rcMonitor.bottom-m.rcMonitor.top+1) return r.bottom-1;
    return r.bottom;
}
