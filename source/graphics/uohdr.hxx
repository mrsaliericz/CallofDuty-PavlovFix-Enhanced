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
struct Output {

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
 ~Output(){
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
 cbuffer Calibration:register(b0){float paper; float ceiling; float preview; float reserved; float xboxGamma;};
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
 float4 pixel(float4 p:SV_Position):SV_Target {
   float3 c=max(scene.Load(int3(p.xy,0)).rgb,0);
   float3 rgb=tone(c);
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
  float constants[8]={(whiteNits < maxNits ? whiteNits : maxNits)/80.f,maxNits/80.f,float(preview),0.f,float(xboxGamma)};
  ctx->UpdateSubresource(calibration.Get(),0,nullptr,constants,0,0);
  ctx->PSSetConstantBuffers(0,1,calibration.GetAddressOf());
  ctx->PSSetShaderResources(0,1,srv.GetAddressOf());ctx->Draw(3,0);
  ID3D11ShaderResourceView* empty=nullptr;ctx->PSSetShaderResources(0,1,&empty);
  ctx->OMSetRenderTargets(0,nullptr,nullptr);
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
