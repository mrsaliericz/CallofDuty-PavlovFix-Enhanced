#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vector>
#include <cstdio>
#include <cstdlib>
struct Target {
 DISPLAYCONFIG_DEVICE_INFO_HEADER id{};
 wchar_t path[128]{};
 bool read(bool& enabled){
  DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2 info{};
  info.header=id;info.header.type=DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2;info.header.size=sizeof(info);
  if(DisplayConfigGetDeviceInfo(&info.header)!=ERROR_SUCCESS||!info.highDynamicRangeSupported)return false;
  enabled=info.highDynamicRangeUserEnabled!=0;
  return true;
 }
 bool find(const wchar_t* name){
  UINT32 np=0,nm=0;
  auto flags=QDC_ONLY_ACTIVE_PATHS;
  if(GetDisplayConfigBufferSizes(flags,&np,&nm))return false;
  std::vector<DISPLAYCONFIG_PATH_INFO> p(np);
  std::vector<DISPLAYCONFIG_MODE_INFO> m(nm);
  if(QueryDisplayConfig(flags,&np,p.data(),&nm,m.data(),nullptr))return false;
  for(UINT32 i=0;i<np;i++){
   DISPLAYCONFIG_SOURCE_DEVICE_NAME s{};
   s.header={DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,sizeof(s),p[i].sourceInfo.adapterId,p[i].sourceInfo.id};
   if(DisplayConfigGetDeviceInfo(&s.header)||_wcsicmp(name,s.viewGdiDeviceName))continue;
   DISPLAYCONFIG_TARGET_DEVICE_NAME t{};
   t.header={DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,sizeof(t),p[i].targetInfo.adapterId,p[i].targetInfo.id};
   if(DisplayConfigGetDeviceInfo(&t.header)||!t.monitorDevicePath[0])continue;
   if(path[0]&&_wcsicmp(path,t.monitorDevicePath))continue;
   wcscpy_s(path,t.monitorDevicePath);id=t.header;return true;
  }
  return false;
 }
 LONG set(bool on){
  DISPLAYCONFIG_SET_HDR_STATE state{};
  state.header=id;state.header.type=DISPLAYCONFIG_DEVICE_INFO_SET_HDR_STATE;state.header.size=sizeof(state);
  state.enableHdr=on;
  return DisplayConfigSetDeviceInfo(&state.header);
 }
};
int wmain(int argc,wchar_t**argv){
 Target target;
 bool original=false;
 if(argc==1){
  if(!target.find(L"\\\\.\\DISPLAY1")||!target.read(original))return 2;
  printf("Windows HDR enabled: %d\n",original);return 0;
 }
 if(argc!=3)return 3;
 DWORD pid=wcstoul(argv[1],nullptr,10);
 HANDLE parent=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
 if(!parent)return 4;
 wchar_t exe[MAX_PATH]{};DWORD len=MAX_PATH;
 if(!QueryFullProcessImageNameW(parent,0,exe,&len)||!wcsrchr(exe,L'\\')||
    (_wcsicmp(wcsrchr(exe,L'\\'),L"\\CoDUOSP.exe") && _wcsicmp(wcsrchr(exe,L'\\'),L"\\CoDSP.exe")))return 5;
 wchar_t key[64];swprintf_s(key,L"Local\\PavlovHDR_%lu",pid);
 HANDLE map=OpenFileMappingW(FILE_MAP_WRITE,FALSE,key);
 if(!map)return 6;
 auto data=(volatile LONG*)MapViewOfFile(map,FILE_MAP_WRITE,0,0,12);
 if(!data)return 7;
 if(!target.find(argv[2])||!target.read(original)){data[1]=-1;return 8;}
 bool last=original,changed=false;
 LONG handled=-1;
 while(WaitForSingleObject(parent,125)==WAIT_TIMEOUT){
  LONG request=data[0];
  if(request==handled)continue;
  handled=request;
  bool now=false;
  if(!target.find(argv[2])||!target.read(now)){data[1]=-1;continue;}
  bool want=request==2?original:request==1;
  if(want!=now){
   auto error=target.set(want);
   if(error){data[1]=-error;continue;}
   changed=want!=original;last=want;
   for(int i=0;i<20;i++){
    Sleep(100);
    if(target.find(argv[2])&&target.read(now)&&now==want)break;
   }
  }
  data[1]=now==want?1+LONG(now):-1;
 }
 bool now=false;
 if(changed&&target.find(argv[2])&&target.read(now)&&now==last)target.set(original);
 return 0;
}
