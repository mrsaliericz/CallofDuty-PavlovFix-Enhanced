#pragma once
#include <d3d11.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <dcomp.h>
#include <wrl/client.h>
#include <cstdio>
#include <new>
#pragma comment(lib,"dcomp.lib")
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"d3dcompiler.lib")
#pragma comment(lib,"dxgi.lib")
namespace UOHdr {
using Microsoft::WRL::ComPtr;
#define UOCHECK(x) do { HRESULT hr_=(x); if(FAILED(hr_)){error=hr_; line=__LINE__;return false;} }while(0)
#define UOGL(r,n,...) using n##Type=r(WINAPI*)(__VA_ARGS__); n##Type n=reinterpret_cast<n##Type>(wglGetProcAddress(#n))
// Same UO SP shader layout as the shadow pass. Copy metadata once per
// material. Never hold a game pointer for later dereference.
struct MaterialTrace {
 struct Entry {
  uintptr_t key;
  char name[65];
  float sort;
  int stages;
  unsigned state[8],batches,surfaces;
 };
 static constexpr unsigned size=8192;
 Entry entries[size]{};
 unsigned used=0,dropped=0,sun=0,lists=0;
 unsigned touched[size]{},count=0;
 FILE* out=nullptr;
 static bool describe(Entry* e,uintptr_t shader){
  __try{
   memcpy(e->name,reinterpret_cast<const void*>(shader),64);
   for(int i=0;i<64 && e->name[i];i++)
    if((unsigned char)e->name[i]<32 || (unsigned char)e->name[i]>126)e->name[i]='?';
   e->sort=*reinterpret_cast<const float*>(shader+0x58);
   int n=*reinterpret_cast<const int*>(shader+0x150);
   e->stages=n>=0 && n<=8?n:0;
   for(int i=0;i<e->stages;i++){
    auto p=*reinterpret_cast<const unsigned*>(shader+0x154+i*4);
    if(p)e->state[i]=*reinterpret_cast<const unsigned*>(uintptr_t(p)+0x684);
   }
   return true;
  }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 }
 void note(uintptr_t shader,int type){
  if(type==2){++sun;return;}
  if(type==3)++lists;
  if(!shader)return;
  unsigned id=unsigned((shader>>4)*2654435761u)>>(32-13);
  while(entries[id].key && entries[id].key!=shader)id=(id+1)&(size-1);
  auto& e=entries[id];
  if(!e.key){
   if(used>=size*3/4){++dropped;return;}
   ++used;e.key=shader;
   if(!describe(&e,shader))strcpy_s(e.name,"<unreadable>");
   fprintf(out,"M\t%u\t%s\t%.3f\t%d",id,e.name,e.sort,e.stages);
   for(int i=0;i<e.stages;i++)fprintf(out,"\t%08X",e.state[i]);
   fputc('\n',out);
  }
  if(!e.batches&&!e.surfaces)touched[count++]=id;
  if(type==1)++e.surfaces;else ++e.batches;
 }
 void finishFrame(ULONGLONG ms,bool sampled){
  if(count||lists||sun){
   fprintf(out,"F\t%llu\t%d\t%u\t%u\t%u",ms,int(sampled),lists,sun,dropped);
   for(unsigned i=0;i<count;i++){
    auto id=touched[i];auto& e=entries[id];
    fprintf(out,"\t%u:%u:%u",id,e.batches,e.surfaces);
    e.surfaces=e.batches=0;
   }
   fputc('\n',out);
  }
  sun=lists=count=dropped=0;
 }
 ~MaterialTrace(){if(out)fclose(out);}
};


struct Output {
 MaterialTrace* trace=nullptr;
 UOGL(HANDLE,wglDXOpenDeviceNV,void*);
 UOGL(BOOL,wglDXCloseDeviceNV,HANDLE);
 UOGL(HANDLE,wglDXRegisterObjectNV,HANDLE,void*,GLuint,GLenum,GLenum);
 UOGL(BOOL,wglDXUnregisterObjectNV,HANDLE,HANDLE);
 UOGL(BOOL,wglDXLockObjectsNV,HANDLE,int,HANDLE*);
 UOGL(BOOL,wglDXUnlockObjectsNV,HANDLE,int,HANDLE*);
 UOGL(void,glGenFramebuffers,GLsizei,GLuint*);
 UOGL(void,glGenRenderbuffers,GLsizei,GLuint*);
 UOGL(void,glBindFramebuffer,GLenum,GLuint);
 UOGL(void,glFramebufferRenderbuffer,GLenum,GLenum,GLenum,GLuint);
 UOGL(GLenum,glCheckFramebufferStatus,GLenum);
 UOGL(void,glBlitFramebuffer,int,int,int,int,int,int,int,int,GLbitfield,GLenum);
 UOGL(void,glDeleteFramebuffers,GLsizei,const GLuint*);
 UOGL(void,glDeleteRenderbuffers,GLsizei,const GLuint*);
 HGLRC rc=wglGetCurrentContext();
 ComPtr<ID3D11Device> dev;
 ComPtr<ID3D11DeviceContext> ctx;
 ComPtr<IDXGISwapChain3> swap;
 ComPtr<IDCompositionDevice> comp;
 ComPtr<IDCompositionTarget> target;
 ComPtr<IDCompositionVisual> visual;
 ComPtr<ID3D11Texture2D> tex,back;
 ComPtr<ID3D11ShaderResourceView> srv;
 ComPtr<ID3D11RenderTargetView> rtv;
 ComPtr<ID3D11VertexShader> vs;
 ComPtr<ID3D11PixelShader> ps;
 ComPtr<ID3D11Buffer> calibration;
 int whiteNits=160, peakNits=0;
 bool preview=false,xboxGamma=false;
 HANDLE dx=nullptr,obj=nullptr;
 GLuint fb=0,rb=0;
 int line=0,w=0,h=0;
 HRESULT error=0;
 float peak=0;
 bool hdr=false,attached=false;
 ComPtr<IDXGIFactory2> factory;
 HMONITOR monitor{};
 HWND owner{};
 ComPtr<ID3D11ComputeShader> meterCS;
 ComPtr<ID3D11Buffer> bins,readback;
 ComPtr<ID3D11UnorderedAccessView> binView;
 static constexpr UINT binCount=1032;
 ULONGLONG start=0,next=0,stamp=0;
 bool pending=false,held=false;
 FILE* stats=nullptr;
 int frames=0;
 bool meterInit(){
  if(binView)return true;
  D3D11_BUFFER_DESC b{};b.ByteWidth=binCount*4;b.Usage=D3D11_USAGE_STAGING;b.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
  UOCHECK(dev->CreateBuffer(&b,nullptr,readback.ReleaseAndGetAddressOf()));
  b.Usage=D3D11_USAGE_DEFAULT;b.CPUAccessFlags=0;b.BindFlags=D3D11_BIND_UNORDERED_ACCESS;
  UOCHECK(dev->CreateBuffer(&b,nullptr,bins.ReleaseAndGetAddressOf()));
  D3D11_UNORDERED_ACCESS_VIEW_DESC view{};view.Format=DXGI_FORMAT_R32_UINT;
  view.ViewDimension=D3D11_UAV_DIMENSION_BUFFER;view.Buffer.NumElements=binCount;
  UOCHECK(dev->CreateUnorderedAccessView(bins.Get(),&view,&binView));
  return true;
 }
 bool beginMeter(ULONGLONG now,const char* path){
  if(stats||!meterCS||!meterInit()||fopen_s(&stats,path,"wx")||!stats)return false;
  fprintf(stats,"ms,samples,whiteNits,peakNits,rawMax,above1,above1_25,above1_5,above2,outputMaxNits,aboveWhite,abovePeak95,meanNits,p50,p90,p99,p999\n");
  char side[200]{};
  sprintf_s(side,"%s.materials.tsv",path);
  trace=new(std::nothrow) MaterialTrace;
  if(!trace || fopen_s(&trace->out,side,"wx")||!trace->out){
   delete trace;trace=nullptr;fclose(stats);stats=nullptr;return false;
  }
  fputs("# M id shader sort stageCount stateBits... | F ms sampled lists celestialCalls dropped id:batches:surfaces...\n",trace->out);
  start=next=now;frames=0;pending=false;
  return true;
 }
 float tickMeter(ULONGLONG now){
  bool down=(GetAsyncKeyState(VK_F11)&0x8000)!=0;
  if(down&&!held&&!stats&&!preview&&GetForegroundWindow()==owner){
   char path[128];SYSTEMTIME t;GetLocalTime(&t);
   sprintf_s(path,"plugins\\UO-HDR-%04u%02u%02u-%02u%02u%02u.csv",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
   beginMeter(now,path);
  }
  held=down;
  if(!stats)return 0;
  if(pending){
   D3D11_MAPPED_SUBRESOURCE m{};
   HRESULT hr=ctx->Map(readback.Get(),0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&m);
   if(SUCCEEDED(hr)){
    auto v=static_cast<const UINT*>(m.pData);
    UINT count=0;double sum=0;
    for(UINT i=0;i<1024;i++){count+=v[i];sum+=i*v[i];}
    float peak=peakNits?float(peakNits):(this->peak>=250 && this->peak<=4000?this->peak:400.f);
    auto pct=[&](double f){UINT n=0;for(UINT i=0;i<1024;i++){n+=v[i];if(n>=count*f)return i*peak/1023.f;}return peak;};
    float rawMax=0,outMax=0;memcpy(&rawMax,v+1024,4);memcpy(&outMax,v+1029,4);
    if(count)fprintf(stats,"%llu,%u,%d,%.1f,%.6f,%u,%u,%u,%u,%.3f,%u,%u,%.3f,%.3f,%.3f,%.3f,%.3f\n",
       stamp-start,count,whiteNits,peak,rawMax,v[1025],v[1026],v[1027],v[1028],outMax,v[1030],v[1031],
       sum*peak/(1023.*count),pct(.5),pct(.9),pct(.99),pct(.999));
    ctx->Unmap(readback.Get(),0);pending=false;
   }else if(hr!=DXGI_ERROR_WAS_STILL_DRAWING)pending=false;
  }
  if(now-start>=8000&&!pending){delete trace;trace=nullptr;fclose(stats);stats=nullptr;return 0;}
  return 1.f+float(frames%64)+0.8f*float((now-start)%8001)/8000.f;
 }
 void sampleMeter(ULONGLONG now){
  if(!stats||pending||now<next||now-start>=8000)return;
  UINT zero[4]={};ctx->ClearUnorderedAccessViewUint(binView.Get(),zero);
  ctx->CSSetShader(meterCS.Get(),nullptr,0);
  ctx->CSSetConstantBuffers(0,1,calibration.GetAddressOf());
  ctx->CSSetShaderResources(0,1,srv.GetAddressOf());
  ctx->CSSetUnorderedAccessViews(0,1,binView.GetAddressOf(),nullptr);
  ctx->Dispatch((w+127)/128,(h+127)/128,1);
  ID3D11ShaderResourceView* empty=nullptr;ID3D11UnorderedAccessView* none=nullptr;
  ctx->CSSetShaderResources(0,1,&empty);ctx->CSSetUnorderedAccessViews(0,1,&none,nullptr);
  ctx->CopyResource(readback.Get(),bins.Get());
  pending=true;stamp=now;next=now+25;++frames;
 }
 ~Output(){
  delete trace;
  if(stats)fclose(stats);
  if(target && comp){target->SetRoot(nullptr);comp->Commit();}
  if(rc==wglGetCurrentContext()){
   if(obj)wglDXUnregisterObjectNV(dx,obj);
   if(fb)glDeleteFramebuffers(1,&fb);
   if(rb)glDeleteRenderbuffers(1,&rb);
  }
  if(dx)wglDXCloseDeviceNV(dx);
 }
 bool current(){
  if(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST)!=monitor)return false;
  if(factory->IsCurrent())return true;
  ComPtr<IDXGIFactory2> fresh;
  UOCHECK(CreateDXGIFactory1(IID_PPV_ARGS(&fresh)));
  ComPtr<IDXGIAdapter1> adapter;
  for(UINT j=0;fresh->EnumAdapters1(j,adapter.ReleaseAndGetAddressOf())==S_OK;++j){
   ComPtr<IDXGIOutput> out;
   for(UINT i=0;adapter->EnumOutputs(i,out.ReleaseAndGetAddressOf())==S_OK;++i){
    ComPtr<IDXGIOutput6> six;
    DXGI_OUTPUT_DESC1 desc{};
    if(SUCCEEDED(out.As(&six)) && SUCCEEDED(six->GetDesc1(&desc)) && desc.Monitor==monitor){
     factory=fresh;
     return desc.ColorSpace==DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
    }
   }
  }
  return false;
 }
 bool init(HWND win,int width,int height,bool test=false){
  owner=win;w=width;h=height;
  UOCHECK(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx));
  ComPtr<IDXGIDevice> d;
  ComPtr<IDXGIAdapter> a;

  UOCHECK(dev.As(&d));UOCHECK(d->GetAdapter(&a));UOCHECK(a->GetParent(IID_PPV_ARGS(&factory)));
  DXGI_SWAP_CHAIN_DESC1 sc{};
  sc.Width=w;sc.Height=h;sc.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;sc.SampleDesc.Count=1;
  sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.BufferCount=2;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
  sc.Scaling=DXGI_SCALING_STRETCH;sc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
  ComPtr<IDXGISwapChain1> chain;
  UOCHECK(factory->CreateSwapChainForComposition(dev.Get(),&sc,nullptr,&chain));
  UOCHECK(chain.As(&swap));
  ComPtr<IDXGIOutput> out;
  for(UINT i=0;a->EnumOutputs(i,out.ReleaseAndGetAddressOf())==S_OK;++i){
   ComPtr<IDXGIOutput6> six;
   DXGI_OUTPUT_DESC1 desc{};
   if(SUCCEEDED(out.As(&six)) && SUCCEEDED(six->GetDesc1(&desc)) && desc.Monitor==MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST)){
    monitor=desc.Monitor;hdr=desc.ColorSpace==DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
    peak=desc.MaxLuminance;break;
   }
  }
  if(!hdr && !test){line=__LINE__;return false;}
  UOCHECK(swap->SetColorSpace1(DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709));
  UOCHECK(DCompositionCreateDevice(d.Get(),IID_PPV_ARGS(&comp)));
  UOCHECK(comp->CreateTargetForHwnd(win,TRUE,&target));
  UOCHECK(comp->CreateVisual(&visual));UOCHECK(visual->SetContent(swap.Get()));
  UOCHECK(swap->GetBuffer(0,IID_PPV_ARGS(&back)));UOCHECK(dev->CreateRenderTargetView(back.Get(),nullptr,&rtv));
  D3D11_TEXTURE2D_DESC t{};
  t.Width=w;t.Height=h;t.Format=sc.Format;t.SampleDesc.Count=t.ArraySize=t.MipLevels=1;
  t.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
  UOCHECK(dev->CreateTexture2D(&t,nullptr,&tex));UOCHECK(dev->CreateShaderResourceView(tex.Get(),nullptr,&srv));
  if(!wglDXOpenDeviceNV||!wglDXRegisterObjectNV||!wglDXCloseDeviceNV||!wglDXUnregisterObjectNV||
     !wglDXLockObjectsNV||!wglDXUnlockObjectsNV||!glGenFramebuffers||!glBlitFramebuffer){line=__LINE__;return false;}
  dx=wglDXOpenDeviceNV(dev.Get());
  if(!dx){line=__LINE__;return false;}
  glGenFramebuffers(1,&fb);glGenRenderbuffers(1,&rb);
  obj=wglDXRegisterObjectNV(dx,tex.Get(),rb,0x8D41,0x0002);
  if(!obj){line=__LINE__;return false;}
  const char* code=R"(
 cbuffer Calibration:register(b0){float paper; float ceiling; float preview; float recording; float xboxGamma;};
 float3 decode(float3 s){
   return pow(s,2.2);
 }
 Texture2D<float4> scene:register(t0);
 float4 vertex(uint i:SV_VertexID):SV_Position {return float4(i==2?3:-1,i==1?3:-1,0,1);}
 float3 tone(float3 c){
   float3 s=min(c,1);
   // The SDR ramp runs after the HDR copy. Apply it here to the diffuse
   // range only, leaving the HDR shoulder and calibration patches intact.
   if(xboxGamma>0.5){
     float3 l=lerp(s/12.92,pow((s+0.055)/1.055,2.4),step(0.04045,s));
     s=lerp(4.5*l,1.099*pow(l,0.45)-0.099,step(0.018,l));
   }
   float3 lin=decode(s);
   float3 extra=max(c-1,0);
   float room=max(ceiling-paper,0.01);
   float3 rgb=lin*paper+room*(1-exp(-extra*(2.275*paper/room)));
   return min(rgb,ceiling);
 }
 RWBuffer<uint> bins:register(u0);
 [numthreads(16,16,1)]
 void measure(uint3 id:SV_DispatchThreadID){
   uint w,h;scene.GetDimensions(w,h);
   uint phase=(uint)recording-1;
   uint2 xy=id.xy*8+uint2(phase%8,phase/8);
   if(xy.x>=w||xy.y>=h)return;
   float3 c=max(scene.Load(int3(xy,0)).rgb,0);
   float raw=max(c.r,max(c.g,c.b));
   float l=dot(tone(c),float3(.2126,.7152,.0722));
   InterlockedAdd(bins[uint(round(saturate(l/ceiling)*1023))],1);
   InterlockedMax(bins[1024],asuint(raw));
   if(raw>1)InterlockedAdd(bins[1025],1);
   if(raw>1.25)InterlockedAdd(bins[1026],1);
   if(raw>1.5)InterlockedAdd(bins[1027],1);
   if(raw>2)InterlockedAdd(bins[1028],1);
   InterlockedMax(bins[1029],asuint(l*80));
   if(l>paper+0.0001)InterlockedAdd(bins[1030],1);
   if(l>ceiling*.95)InterlockedAdd(bins[1031],1);
 }
 float4 pixel(float4 p:SV_Position):SV_Target {
   float3 c=max(scene.Load(int3(p.xy,0)).rgb,0);
   float3 rgb=tone(c);
   if(recording>0){
     uint w,h;scene.GetDimensions(w,h);
     float2 q=(p.xy/float2(w,h)-float2(.42,.043))/float2(.16,.008);
     if(all(q>=0)&&all(q<1))return float4(q.x<frac(recording)*1.25?float3(.02,1.8,.65):float3(.04,.04,.04),1);
   }
   if(preview>0.5){
     uint w,h;scene.GetDimensions(w,h);
     float2 uv=p.xy/float2(w,h);
     float2 q=(uv-float2(.021,.235))/float2(.083,.53);
     if(all(q>=0)&&all(q<1)){
       float y=q.y;
       float l=0;
       if(y<.265){
         float2 d=abs(float2(q.x-.5,(y-.1325)*3.58));
         l=ceiling*((max(d.x,d.y)<.22 && min(d.x,d.y)<.055)?.90:1);
       }else if(y>.29 && y<.555)l=paper;
       else if(y>.58){
         float v=floor((1-y)/.42*7)/42.0;
         l=paper*decode(v.xxx).x;
       }
       rgb=l.xxx;
     }
   }
   return float4(min(rgb,ceiling),1);
 })";
  D3D11_BUFFER_DESC cb{};cb.ByteWidth=32;cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
  UOCHECK(dev->CreateBuffer(&cb,nullptr,&calibration));
  const D3D_SHADER_MACRO* defs=nullptr;
  ComPtr<ID3DBlob> v,p;
  UOCHECK(D3DCompile(code,strlen(code),nullptr,defs,nullptr,"vertex","vs_5_0",0,0,&v,nullptr));
  UOCHECK(D3DCompile(code,strlen(code),nullptr,defs,nullptr,"pixel","ps_5_0",0,0,&p,nullptr));
  UOCHECK(dev->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
  UOCHECK(dev->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
  ComPtr<ID3DBlob> cs;
  if(SUCCEEDED(D3DCompile(code,strlen(code),nullptr,defs,nullptr,"measure","cs_5_0",0,0,&cs,nullptr)))
   dev->CreateComputeShader(cs->GetBufferPointer(),cs->GetBufferSize(),nullptr,&meterCS);
  return true;
 }
 bool render(GLuint source){
  if(!wglDXLockObjectsNV(dx,1,&obj)){line=__LINE__;return false;}
  glBindFramebuffer(0x8CA8,source);glBindFramebuffer(0x8CA9,fb);
  glFramebufferRenderbuffer(0x8CA9,0x8CE0,0x8D41,rb);
  bool ok=glCheckFramebufferStatus(0x8CA9)==0x8CD5;
  if(ok) glBlitFramebuffer(0,0,w,h,0,h,w,0,GL_COLOR_BUFFER_BIT,GL_NEAREST);
  glBindFramebuffer(0x8CA9,0);
  if(!wglDXUnlockObjectsNV(dx,1,&obj)||!ok){line=__LINE__;return false;}
  D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};
  ctx->RSSetViewports(1,&vp);
  ctx->OMSetRenderTargets(1,rtv.GetAddressOf(),nullptr);
  ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
  float maxNits=peakNits>0 ? float(peakNits) : (peak>=250 && peak<=4000 ? peak : 400.f);
  auto now=GetTickCount64();
  float recording=tickMeter(now);
  float constants[8]={(whiteNits < maxNits ? whiteNits : maxNits)/80.f,maxNits/80.f,float(preview),recording,float(xboxGamma)};
  ctx->UpdateSubresource(calibration.Get(),0,nullptr,constants,0,0);
  ctx->PSSetConstantBuffers(0,1,calibration.GetAddressOf());
  ctx->PSSetShaderResources(0,1,srv.GetAddressOf());ctx->Draw(3,0);
  ID3D11ShaderResourceView* empty=nullptr;ctx->PSSetShaderResources(0,1,&empty);
  ctx->OMSetRenderTargets(0,nullptr,nullptr);
  if(trace)trace->finishFrame(now-start,!pending && now>=next && now-start<8000);
  sampleMeter(now);
  return true;
 }
 int lastW=0,lastH=0;
 bool show(){
  RECT r{};
  if(!GetClientRect(owner,&r))return false;
  if(r.right>0 && r.bottom>0 && (r.right!=lastW || r.bottom!=lastH)){
   MONITORINFO mi{sizeof(mi)};
   int visibleHeight=r.bottom;
   if(GetMonitorInfoW(monitor,&mi) && visibleHeight==mi.rcMonitor.bottom-mi.rcMonitor.top+1)
    --visibleHeight;
   D2D_MATRIX_3X2_F scale{float(r.right)/w,0,0,float(visibleHeight)/h,0,0};
   UOCHECK(visual->SetTransform(scale));
   lastW=r.right;lastH=r.bottom;
   if(attached){UOCHECK(comp->Commit());}
  }
  UOCHECK(swap->Present(0,0));
  if(!attached){UOCHECK(target->SetRoot(visual.Get()));UOCHECK(comp->Commit());attached=true;}
  return true;
 }
};
#undef UOCHECK
#undef UOGL
}
