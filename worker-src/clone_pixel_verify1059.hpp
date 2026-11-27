#pragma once
#include <vector>
#include <cstring>
#include <chrono>
#include <cstdio>
// Explicit verification entry only. Never called from production capture.
inline int verifyDisplayCloneNative1059(void* frames,uint32_t W,uint32_t H){
 const size_t bytes=size_t(W)*H*4;
 if(W!=1920||H!=1080||!frames)throw std::runtime_error("Clone1059 verify requires exactly bounded1920x1080 fixture");
 const char*dir=getenv("SMX_BENCH_DIR");if(!dir)throw std::runtime_error("Clone1059 verify workspace log path required");
 const std::string stopPath=std::string(dir)+"\\STOP";
 auto stopped=[&]{return GetFileAttributesA(stopPath.c_str())!=INVALID_FILE_ATTRIBUTES;};
 auto checked=[](HRESULT hr,const char*phase){if(FAILED(hr)){smx_log_fprintf989(stderr,"CLONE_VERIFY1059 phase=%s hr=0x%08lx\n",phase,static_cast<unsigned long>(hr));throw std::runtime_error(phase);}};
 ComPtr<ID3D11Device> cap;ComPtr<ID3D11DeviceContext> capContext;D3D_FEATURE_LEVEL fl{};
 checked(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&cap,&fl,&capContext),"capture_device");
 ComPtr<IDXGIDevice> capDx;checked(cap.As(&capDx),"capture_dxgi");ComPtr<IDXGIAdapter> adapter;checked(capDx->GetAdapter(&adapter),"capture_adapter");
 ComPtr<ID3D11Device> display;ComPtr<ID3D11DeviceContext> displayContext;
 checked(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&display,&fl,&displayContext),"display_device");
 GpuGraphBridge bridge(cap.Get(),capContext.Get());bridge.setDisplayDevice700(display.Get());bridge.enableNativeSync948();
 // Original remains Vulkan-native imported input. Clone remains D3D-only keyed shared.
 auto original=bridge.makeOriginalTexture();auto clone=bridge.makeDisplayOriginal729();
 auto*alias=bridge.displayTexture700(clone.Get());
 ComPtr<ID3D11Device5> cd5,dd5;ComPtr<ID3D11DeviceContext4> cc4,dc4;
 checked(cap.As(&cd5),"capture_device5");checked(display.As(&dd5),"display_device5");checked(capContext.As(&cc4),"capture_context4");checked(displayContext.As(&dc4),"display_context4");
 ComPtr<ID3D11Fence> captureDone,displayDone;
 checked(cd5->CreateFence(0,D3D11_FENCE_FLAG_NONE,IID_PPV_ARGS(&captureDone)),"capture_fence");
 checked(dd5->CreateFence(0,D3D11_FENCE_FLAG_NONE,IID_PPV_ARGS(&displayDone)),"display_fence");
 BridgeHandle captureEvent,displayEvent;captureEvent.value=CreateEventW(nullptr,TRUE,FALSE,nullptr);displayEvent.value=CreateEventW(nullptr,TRUE,FALSE,nullptr);
 if(!captureEvent.value||!displayEvent.value)throw std::runtime_error("Clone1059 verify events");
 auto wait=[&](ID3D11Fence*f,UINT64 value,HANDLE event,const char*phase){
  ResetEvent(event);checked(f->SetEventOnCompletion(value,event),phase);auto limit=std::chrono::steady_clock::now()+std::chrono::seconds(3);
  for(;;){auto v=f->GetCompletedValue();if(v==UINT64_MAX)throw std::runtime_error("Clone1059 verify fence_invalid");if(v>=value)return;
   // On STOP, finish already-submitted work before releasing shared owners; do not submit another pattern.
   DWORD w=WaitForSingleObject(event,25);if(w!=WAIT_OBJECT_0&&w!=WAIT_TIMEOUT)throw std::runtime_error("Clone1059 verify fence wait failure");
   if(std::chrono::steady_clock::now()>=limit)throw std::runtime_error("Clone1059 verify fence timeout");
  }
 };
 D3D11_TEXTURE2D_DESC desc{};desc.Width=W;desc.Height=H;desc.MipLevels=desc.ArraySize=1;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;
 ComPtr<ID3D11Texture2D> back;checked(display->CreateTexture2D(&desc,nullptr,&back),"display_back");
 desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
 ComPtr<ID3D11Texture2D> stage;checked(display->CreateTexture2D(&desc,nullptr,&stage),"display_staging");
 std::vector<unsigned char> reference(bytes),observed(bytes);uint64_t errors=0;unsigned patterns=0;
 auto started=std::chrono::steady_clock::now();
 for(unsigned k=0;k<2&&!stopped();++k){
  for(size_t i=0;i<bytes;i+=4){const auto*in=static_cast<unsigned char*>(frames)+k*bytes;reference[i]=in[i+2];reference[i+1]=in[i+1];reference[i+2]=in[i];reference[i+3]=in[i+3];}
  desc.Usage=D3D11_USAGE_DEFAULT;desc.CPUAccessFlags=0;D3D11_SUBRESOURCE_DATA init{reference.data(),W*4,0};ComPtr<ID3D11Texture2D> source;
  checked(cap->CreateTexture2D(&desc,&init,&source),"capture_source");
  auto native=bridge.access948(original.Get(),capContext.Get());if(!native)throw std::runtime_error("Clone1059 original native sync missing");
  ComPtr<IDXGIKeyedMutex> cloneLock;checked(clone.As(&cloneLock),"clone_keyed");
  {BridgeLock lock(cloneLock.Get());capContext->CopyResource(original.Get(),source.Get());capContext->CopyResource(clone.Get(),original.Get());auto*m=lock.mutex;lock.mutex=nullptr;checked(m->ReleaseSync(0),"capture_clone_release");}
  native->signal();checked(cc4->Signal(captureDone.Get(),k+1),"capture_signal");capContext->Flush();native.reset();
  wait(captureDone.Get(),k+1,captureEvent.value,"capture_ready");if(stopped())break;
  ComPtr<IDXGIKeyedMutex> aliasLock;checked(alias->QueryInterface(IID_PPV_ARGS(&aliasLock)),"display_alias_keyed");
  {BridgeLock lock(aliasLock.Get());displayContext->CopyResource(back.Get(),alias);displayContext->CopyResource(stage.Get(),back.Get());auto*m=lock.mutex;lock.mutex=nullptr;checked(m->ReleaseSync(0),"display_clone_release");}
  checked(dc4->Signal(displayDone.Get(),k+1),"display_signal");displayContext->Flush();
  wait(displayDone.Get(),k+1,displayEvent.value,"display_ready");
  D3D11_MAPPED_SUBRESOURCE map{};checked(displayContext->Map(stage.Get(),0,D3D11_MAP_READ,0,&map),"completed_staging_map");
  if(map.RowPitch<W*4){displayContext->Unmap(stage.Get(),0);throw std::runtime_error("Clone1059 staging pitch");}
  for(uint32_t y=0;y<H;++y)memcpy(observed.data()+size_t(y)*W*4,static_cast<unsigned char*>(map.pData)+size_t(y)*map.RowPitch,W*4);
  displayContext->Unmap(stage.Get(),0);
  uint64_t frameErrors=0;for(size_t i=0;i<bytes;++i)frameErrors+=observed[i]!=reference[i];errors+=frameErrors;++patterns;
  smx_log_fprintf989(stderr,"CLONE_VERIFY1059 pattern=%u full_BGRA_bytes=%llu byte_mismatches=%llu capture_fence=%llu display_fence=%llu\n",k,(unsigned long long)bytes,(unsigned long long)frameErrors,(unsigned long long)captureDone->GetCompletedValue(),(unsigned long long)displayDone->GetCompletedValue());
  if(frameErrors)break;
 }
 const bool pass=patterns==2&&errors==0&&!stopped();const double wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
 const std::string out=std::string(dir)+"\\app-clone-native1059.json";FILE*f=smx_log_fopen989(out.c_str(),"wb");
 if(!f)throw std::runtime_error("Clone1059 report file");
 smx_log_fprintf989(f,"{\"pass\":%s,\"patterns\":%u,\"width\":%u,\"height\":%u,\"bytes_per_pattern\":%llu,\"byte_mismatches\":%llu,\"wall_seconds\":%.9f,\"capture_completed\":%llu,\"display_completed\":%llu,\"native_original\":true,\"D3D_only_clone\":true,\"split_display\":true,\"submitted_model_work\":0,\"mathematical_teacher_rerun\":false,\"physical_display_verified\":false,\"STOP\":%s,\"scope\":\"explicit bounded clone-copy transport correctness; full BGRA including alpha; not performance or model acceptance\"}\n",pass?"true":"false",patterns,W,H,(unsigned long long)bytes,(unsigned long long)errors,wall,(unsigned long long)captureDone->GetCompletedValue(),(unsigned long long)displayDone->GetCompletedValue(),stopped()?"true":"false");
 smx_log_fclose989(f);return pass?0:4;
}
