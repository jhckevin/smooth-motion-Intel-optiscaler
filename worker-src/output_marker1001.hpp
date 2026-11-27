#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <chrono>
#include <memory>
#include <cstdlib>
#include <cstring>
#include "marker_geometry1017.hpp"
namespace probe1001 {
using Microsoft::WRL::ComPtr;
class OutputMarker {
 struct Slot {ComPtr<ID3D11Texture2D> tex;ComPtr<ID3D11Query> done;bool busy=false,bound=false,generated=false;unsigned present=0;double source=0,copyCpu=0;std::unique_ptr<marker1017::Geometry>geometry;};
 std::array<Slot,8> slots;unsigned cursor=0;FILE*log=nullptr;ID3D11Device*dev=nullptr;ID3D11DeviceContext*context=nullptr;unsigned format=0;unsigned dropped=0;bool compact1017=false,layoutLogged1017=false;
 static double qpc(){LARGE_INTEGER f,t;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);return double(t.QuadPart)/f.QuadPart;}
 static void checked(HRESULT h){if(FAILED(h))throw std::runtime_error("Output marker GPU failure; stop diagnostic");}
public:
 OutputMarker(ID3D11Device*d,ID3D11DeviceContext*c):dev(d),context(c){const char*mode=getenv("SMX_MARKER_COMPACT1017");compact1017=mode&&strcmp(mode,"1")==0;fprintf(stderr,"MARKER_CONFIG1017 compact_requested=%u default=0 observer_only=1 marker_samples=48 shader_model_unchanged=1\n",unsigned(compact1017));log=fopen("app-marker1001.csv","wb");if(!log)throw std::runtime_error("Output marker log unavailable");fprintf(log,"present_id,generated,source_qpc,copy_cpu_qpc,readback_qpc,decode_valid,operation,minimum_contrast");for(int i=0;i<48;++i)fprintf(log,",v%d",i);fprintf(log,"\n");}
 ~OutputMarker(){if(log){fprintf(log,"# dropped_busy_probes=%u\n",dropped);fclose(log);}}
 void poll(){for(auto&s:slots)if(s.busy&&s.bound){BOOL done=FALSE;HRESULT hr=context->GetData(s.done.Get(),&done,sizeof(done),D3D11_ASYNC_GETDATA_DONOTFLUSH);checked(hr);if(hr!=S_OK||!done)continue;D3D11_MAPPED_SUBRESOURCE data{};hr=context->Map(s.tex.Get(),0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&data);if(hr==DXGI_ERROR_WAS_STILL_DRAWING)continue;checked(hr);unsigned value=0;bool valid=true;double minContrast=1;unsigned v[48];auto*b=static_cast<unsigned char*>(data.pData);for(unsigned i=0;i<48;++i){size_t off=compact1017?s.geometry->compactByteOffset(i,data.RowPitch):size_t(i)*4;v[i]=(unsigned(b[off])+b[off+1]+b[off+2])/3;}
  for(unsigned i=0;i<24;++i){double a=v[i]/255.,z=v[i+24]/255.;minContrast=std::min(minContrast,std::abs(a-z));if(std::abs(a-z)<.3||std::abs(a+z-1)>.35)valid=false;if(a>z)value|=1u<<i;}unsigned op=(value>>4)&65535,crc=(op^(op>>4)^(op>>8)^(op>>12)^9)&15;if((value&15)!=10||((value>>20)&15)!=crc)valid=false;context->Unmap(s.tex.Get(),0);fprintf(log,"%u,%u,%.9f,%.9f,%.9f,%u,%u,%.6f",s.present,unsigned(s.generated),s.source,s.copyCpu,qpc(),unsigned(valid),op,minContrast);for(unsigned x:v)fprintf(log,",%u",x);fprintf(log,"\n");s.busy=false;}
 }
 int enqueue(ID3D11Texture2D*from,bool generated,double source){poll();int selected=-1;for(unsigned i=0;i<slots.size();++i){unsigned j=(cursor+i)%slots.size();if(!slots[j].busy){selected=int(j);cursor=(j+1)%slots.size();break;}}if(selected<0){++dropped;return -1;}auto&s=slots[selected];D3D11_TEXTURE2D_DESC d{};from->GetDesc(&d);if(d.SampleDesc.Count!=1||d.MipLevels!=1)throw std::runtime_error("Unsupported marker texture layout");if(!s.tex){if(compact1017)s.geometry=std::make_unique<marker1017::Geometry>(d.Width,d.Height);D3D11_TEXTURE2D_DESC t{};t.Width=compact1017?s.geometry->span:48;t.Height=compact1017?2:1;t.ArraySize=1;t.MipLevels=1;t.Format=d.Format;t.SampleDesc.Count=1;t.Usage=D3D11_USAGE_STAGING;t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;checked(dev->CreateTexture2D(&t,nullptr,&s.tex));D3D11_QUERY_DESC q{D3D11_QUERY_EVENT,0};checked(dev->CreateQuery(&q,&s.done));format=unsigned(d.Format);}if(format!=unsigned(d.Format))throw std::runtime_error("Marker texture format changed");if(compact1017&&(s.geometry->width!=d.Width||s.geometry->height!=d.Height))throw std::runtime_error("Compact marker source shape changed; stop diagnostic, no stale staging reuse");
  if(!layoutLogged1017){layoutLogged1017=true;marker1017::Geometry geometry(d.Width,d.Height);FILE*layout=fopen("app-marker-layout1017.json","wb");if(!layout)throw std::runtime_error("Marker layout log unavailable");fprintf(layout,"{\"candidate\":\"R1017\",\"compact\":%s,\"default_compact\":false,\"source_width\":%u,\"source_height\":%u,\"source_format_raw\":%u,\"sample_count\":48,\"copy_commands_per_marker\":%u,\"staging_width\":%u,\"staging_height\":%u,\"logical_copied_bytes\":%llu,\"source_x0\":%u,\"source_last_x\":%u,\"source_y0\":%u,\"source_y1\":%u,\"RowPitch_used\":%s,\"channels_and_integer_order_unchanged\":true,\"GPU_source_lease_fence_query_and_QPC_lifetime_unchanged\":true,\"scope\":\"Observer sampling only; physical scanout, quality and timing gains unverified\"}\n",compact1017?"true":"false",d.Width,d.Height,unsigned(d.Format),compact1017?2:48,compact1017?geometry.span:48,compact1017?2:1,(unsigned long long)(compact1017?geometry.logicalCopyBytes():192),geometry.x0,geometry.x.back(),geometry.y[0],geometry.y[1],compact1017?"true":"false");if(fclose(layout)!=0)throw std::runtime_error("Marker layout log write failed");}
  s.busy=true;s.bound=false;s.generated=generated;s.source=source;s.copyCpu=qpc();
  if(compact1017){const auto&g=*s.geometry;for(unsigned row=0;row<2;++row){D3D11_BOX box{g.x0,g.y[row],0,g.x0+g.span,g.y[row]+1,1};context->CopySubresourceRegion(s.tex.Get(),0,0,row,0,from,0,&box);}}else{for(unsigned row=0;row<2;++row)for(unsigned i=0;i<24;++i){unsigned x=d.Width/10+(2*i+1)*d.Width/96;unsigned y=d.Height*4/5+(2*row+1)*d.Height/48;D3D11_BOX box{x,y,0,x+1,y+1,1};context->CopySubresourceRegion(s.tex.Get(),0,row*24+i,0,0,from,0,&box);}}context->End(s.done.Get());return selected;
 }
 void bind(int slot,unsigned present){if(slot>=0){slots[slot].present=present;slots[slot].bound=true;}poll();}
};
}
