#pragma once
#include "canvas1107_shaders.hpp"
#include <d3d11.h>
#include <winrt/base.h>
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
// Own display device only. Shader bytecode is compiled on remote development host.
class CanvasScaler1107{
 template<class T>using P=winrt::com_ptr<T>;
 P<ID3D11Device>d;P<ID3D11DeviceContext>c;P<ID3D11VertexShader>vs;P<ID3D11PixelShader>ps;P<ID3D11SamplerState>sampler;P<ID3D11DepthStencilState>depth;
 struct S{P<ID3D11Texture2D>texture;P<ID3D11ShaderResourceView>view;};std::vector<S>sources;
 struct R{P<ID3D11Texture2D>texture;P<ID3D11RenderTargetView>view;};std::vector<R>targets;
 bool dumped=false;
 static std::string path(const char*n){auto*r=getenv("SMX_BENCH_DIR");return r?std::string(r)+"\\"+n:std::string(n);}
 void dump(ID3D11Texture2D*t,const char*n){
  D3D11_TEXTURE2D_DESC q{};t->GetDesc(&q);if(q.Format!=DXGI_FORMAT_B8G8R8A8_UNORM||uint64_t(q.Width)*q.Height>16777216)throw std::runtime_error("Canvas diagnostic dimensions/format invalid");
  q.Usage=D3D11_USAGE_STAGING;q.BindFlags=q.MiscFlags=0;q.CPUAccessFlags=D3D11_CPU_ACCESS_READ;P<ID3D11Texture2D>s;winrt::check_hresult(d->CreateTexture2D(&q,nullptr,s.put()));c->CopyResource(s.get(),t);c->Flush();
  D3D11_MAPPED_SUBRESOURCE m{};winrt::check_hresult(c->Map(s.get(),0,D3D11_MAP_READ,0,&m));
  FILE*f=std::fopen(path(n).c_str(),"wb");if(!f){c->Unmap(s.get(),0);throw std::runtime_error("Canvas diagnostic file failed");}
  bool ok=m.RowPitch>=q.Width*4;for(UINT y=0;ok&&y<q.Height;y++)ok=std::fwrite((char*)m.pData+y*m.RowPitch,1,q.Width*4,f)==q.Width*4;
  std::fclose(f);c->Unmap(s.get(),0);if(!ok)throw std::runtime_error("Canvas diagnostic short write");
 }
 public:
 CanvasScaler1107(ID3D11Device*device,ID3D11DeviceContext*context){
  d.copy_from(device);c.copy_from(context);
  winrt::check_hresult(d->CreateVertexShader(canvas_vs1107,sizeof(canvas_vs1107),nullptr,vs.put()));
  winrt::check_hresult(d->CreatePixelShader(canvas_ps1107,sizeof(canvas_ps1107),nullptr,ps.put()));
  D3D11_SAMPLER_DESC s{};s.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;s.ComparisonFunc=D3D11_COMPARISON_NEVER;s.MaxLOD=0;s.MaxAnisotropy=1;winrt::check_hresult(d->CreateSamplerState(&s,sampler.put()));
  D3D11_DEPTH_STENCIL_DESC z{};z.DepthEnable=FALSE;z.StencilEnable=FALSE;winrt::check_hresult(d->CreateDepthStencilState(&z,depth.put()));
 }
 void draw(ID3D11Texture2D*dest,ID3D11Texture2D*src,bool generated){
  D3D11_TEXTURE2D_DESC a{},b{};src->GetDesc(&a);dest->GetDesc(&b);
  if(!a.Width||!a.Height||!b.Width||!b.Height||a.Format!=b.Format||a.Format!=DXGI_FORMAT_B8G8R8A8_UNORM||a.SampleDesc.Count!=1||b.SampleDesc.Count!=1)throw std::runtime_error("Canvas source/destination contract failed");
  S*s=nullptr;for(auto&v:sources)if(v.texture.get()==src){s=&v;break;}
  if(!s){if(sources.size()>=64)throw std::runtime_error("Canvas SRV cache exhausted");S v;v.texture.copy_from(src);winrt::check_hresult(d->CreateShaderResourceView(src,nullptr,v.view.put()));sources.push_back(std::move(v));s=&sources.back();}
  R*r=nullptr;for(auto&v:targets)if(v.texture.get()==dest){r=&v;break;}
  if(!r){if(targets.size()>=8)throw std::runtime_error("Canvas RTV cache exhausted");R v;v.texture.copy_from(dest);winrt::check_hresult(d->CreateRenderTargetView(dest,nullptr,v.view.put()));targets.push_back(std::move(v));r=&targets.back();}
  const float scale=std::min(float(b.Width)/a.Width,float(b.Height)/a.Height),w=a.Width*scale,h=a.Height*scale;
  D3D11_VIEWPORT vp{(b.Width-w)*.5f,(b.Height-h)*.5f,w,h,0,1};const float black[4]={0,0,0,1};
  auto*rt=r->view.get();c->OMSetRenderTargets(1,&rt,nullptr);c->OMSetBlendState(nullptr,nullptr,UINT_MAX);c->OMSetDepthStencilState(depth.get(),0);c->RSSetState(nullptr);c->ClearRenderTargetView(rt,black);c->RSSetViewports(1,&vp);
  c->IASetInputLayout(nullptr);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->VSSetShader(vs.get(),nullptr,0);c->PSSetShader(ps.get(),nullptr,0);auto*sr=s->view.get();auto*sm=sampler.get();c->PSSetShaderResources(0,1,&sr);c->PSSetSamplers(0,1,&sm);c->Draw(3,0);
  ID3D11ShaderResourceView*nil=nullptr;c->PSSetShaderResources(0,1,&nil);ID3D11RenderTargetView*noRT=nullptr;c->OMSetRenderTargets(1,&noRT,nullptr);
  if(generated&&!dumped&&getenv("SMX_NATIVE_PROOF1100")){
   dumped=true;dump(src,"canvas1107-source.bgra");dump(dest,"canvas1107-output.bgra");
   FILE*f=std::fopen(path("canvas1107.json").c_str(),"wb");if(!f)throw std::runtime_error("Canvas metadata file failed");
   std::fprintf(f,"{\"source_w\":%u,\"source_h\":%u,\"canvas_w\":%u,\"canvas_h\":%u,\"viewport_x\":%.9f,\"viewport_y\":%.9f,\"viewport_w\":%.9f,\"viewport_h\":%.9f,\"linear_clamp\":true,\"model_dimensions_unchanged\":true,\"diagnostic_only\":true}\n",a.Width,a.Height,b.Width,b.Height,double(vp.TopLeftX),double(vp.TopLeftY),double(vp.Width),double(vp.Height));std::fclose(f);
  }
 }
};

