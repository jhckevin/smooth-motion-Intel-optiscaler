#include "smx_ipc.h"
static SmxIpc* smxWorker=nullptr;
static HANDLE smxParent=nullptr;
extern "C" int smx_worker_one_session(){return smxWorker!=nullptr;}
extern "C" int smx_xmx_matches_luid(const unsigned char*luid,int valid){return !smxWorker||(valid&&!memcmp(luid,&smxWorker->adapter,sizeof(LUID)));}
static HANDLE ipcHandle(uint64_t h){return reinterpret_cast<HANDLE>(uintptr_t(h));}
static bool smxWorkerStop(){return WaitForSingleObject(ipcHandle(smxWorker->stopEvent),0)==WAIT_OBJECT_0||WaitForSingleObject(smxParent,0)==WAIT_OBJECT_0;}
static double workerQpc(){LARGE_INTEGER q,f;QueryPerformanceCounter(&q);QueryPerformanceFrequency(&f);return double(q.QuadPart)/f.QuadPart;}
static int smxWorkerSession(){
 using Microsoft::WRL::ComPtr;
 try {
  if(smx_graph_extent830(smxWorker->width,smxWorker->height))throw std::runtime_error("native extent rejected");
  const auto*g=smx_graph_interop_context();
  if(memcmp(g->luid,&smxWorker->adapter,sizeof(LUID)))throw std::runtime_error("Vulkan adapter LUID differs from game");
  ComPtr<IDXGIFactory4> factory;winrt::check_hresult(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
  ComPtr<IDXGIAdapter> ad;winrt::check_hresult(factory->EnumAdapterByLuid(smxWorker->adapter,IID_PPV_ARGS(&ad)));
  ComPtr<ID3D11Device>d;ComPtr<ID3D11DeviceContext>c;
  D3D_FEATURE_LEVEL fl;winrt::check_hresult(D3D11CreateDevice(ad.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d,&fl,&c));
  ComPtr<ID3D11Device1>d1;ComPtr<ID3D11Device5>d5;ComPtr<ID3D11DeviceContext4>c4;winrt::check_hresult(d.As(&d1));winrt::check_hresult(d.As(&d5));winrt::check_hresult(c.As(&c4));
  ComPtr<ID3D11Texture2D>src[SMX_SLOTS],dst[3];
  for(unsigned i=0;i<SMX_SLOTS;i++)winrt::check_hresult(d1->OpenSharedResource1(ipcHandle(smxWorker->input[i]),IID_PPV_ARGS(&src[i])));
  for(unsigned i=0;i<3;i++)winrt::check_hresult(d1->OpenSharedResource1(ipcHandle(smxWorker->output[i]),IID_PPV_ARGS(&dst[i])));
  ComPtr<ID3D11Fence>inputFence,outputFence;
  winrt::check_hresult(d5->OpenSharedFence(ipcHandle(smxWorker->inputFence),IID_PPV_ARGS(&inputFence)));
  winrt::check_hresult(d5->OpenSharedFence(ipcHandle(smxWorker->outputFence),IID_PPV_ARGS(&outputFence)));
  GpuGraphBridge bridge(d.Get(),c.Get());bridge.enableNativeSync948();bridge.enableSequentialNativeReuse();
  auto first=bridge.makeOriginalTexture(),second=bridge.makeOriginalTexture();
  ComPtr<ID3D11Texture2D>generated[3];for(auto&v:generated)v=bridge.makeOutputTexture();
  CanvasScaler1107 blit(d.Get(),c.Get());
  // Check both descriptors. For identical native BGRA textures use a copy without
  // introducing another render pass or sampling the shared input.
  auto copyNative=[&](ID3D11Texture2D* to,ID3D11Texture2D* from){
   D3D11_TEXTURE2D_DESC a{},b{};from->GetDesc(&a);to->GetDesc(&b);
   if(a.Width!=b.Width||a.Height!=b.Height||a.Format!=DXGI_FORMAT_B8G8R8A8_UNORM||
      a.Format!=b.Format||a.MipLevels!=b.MipLevels||a.ArraySize!=b.ArraySize||
      a.SampleDesc.Count!=1||b.SampleDesc.Count!=1||a.SampleDesc.Quality!=b.SampleDesc.Quality)
    return false;
   c->CopyResource(to,from);return true;
  };
  // Prime D3D driver rendering and the true native inference before publishing ready.
  // These are synthetic startup operations, never counted as generated game frames.
  double warmBegin=workerQpc();
  {
   auto a=bridge.access948(first.Get(),c.Get()),b=bridge.access948(second.Get(),c.Get());
   if(!a||!b)throw std::runtime_error("warmup native leases unavailable");
   ComPtr<ID3D11RenderTargetView>rt;winrt::check_hresult(d->CreateRenderTargetView(second.Get(),nullptr,&rt));
   const float grey[4]={.125f,.25f,.5f,1};c->ClearRenderTargetView(rt.Get(),grey);
   blit.draw(first.Get(),second.Get(),false);a->signal();b->signal();c->Flush();
  }
  bridge.setDirectPair(first.Get(),second.Get());bridge.setDirectOutput(generated[0].Get());bridge.setPairKeys943(0,0);bridge.setWarpPhase1093(0);bridge.submit905(0);double warmGpu=bridge.finish905(0);
  {
   auto read=bridge.access948(generated[0].Get(),c.Get());if(!read)throw std::runtime_error("warmup output lease missing");
   if(!copyNative(dst[0].Get(),generated[0].Get()))blit.draw(dst[0].Get(),generated[0].Get(),false);
   read->signal();
   ComPtr<ID3D11Fence>finished;winrt::check_hresult(d5->CreateFence(0,D3D11_FENCE_FLAG_NONE,IID_PPV_ARGS(&finished)));
   HANDLE ev=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!ev)throw std::runtime_error("warmup event failed");
   winrt::check_hresult(c4->Signal(finished.Get(),1));c->Flush();winrt::check_hresult(finished->SetEventOnCompletion(1,ev));DWORD wake=WaitForSingleObject(ev,500);CloseHandle(ev);if(wake!=WAIT_OBJECT_0)throw std::runtime_error("warmup GPU fence timeout; no retry");
  }
  smx_log_fprintf989(stderr,"NATIVE_XMX_WARMUP gpu_ms=%.6f service_ms=%.6f synthetic_only=1 counted_game_generated_frames=0\n",warmGpu,(workerQpc()-warmBegin)*1000);
  if(smxWorker->outputFormat!=DXGI_FORMAT_B8G8R8A8_UNORM)throw std::runtime_error("GPU-copy candidate requires BGRA8 output");
  HANDLE outputs[3]={ipcHandle(smxWorker->output[0]),ipcHandle(smxWorker->output[1]),ipcHandle(smxWorker->output[2])};
  bridge.importFfxTargets(outputs,ipcHandle(smxWorker->outputFence));
  InterlockedExchange(&smxWorker->ready,1);SetEvent(ipcHandle(smxWorker->readyEvent));
  HANDLE events[]={ipcHandle(smxWorker->stopEvent),smxParent,ipcHandle(smxWorker->requestEvent)};
  uint64_t previous=0,cachedSecondSerial=0,reusedInputs=0;
  while(!smxWorkerStop()){
   DWORD wake=WaitForMultipleObjects(3,events,FALSE,250);
   if(wake==WAIT_TIMEOUT)continue;if(wake<WAIT_OBJECT_0||wake>WAIT_OBJECT_0+2)throw std::runtime_error("Worker event wait failed");
   if(wake!=WAIT_OBJECT_0+2)break;
   uint64_t id=smxWorker->requestId;unsigned count=smxWorker->generatedCount;
   const auto firstSlot=smxWorker->firstSlot,secondSlot=smxWorker->secondSlot;
   const auto firstSerial=smxWorker->firstSerial,secondSerial=smxWorker->secondSerial;
   if(id<=previous||firstSlot>=SMX_SLOTS||secondSlot>=SMX_SLOTS||(count!=1&&count!=3))throw std::runtime_error("IPC request identity or count invalid");
   InterlockedExchange(&smxWorker->busy,1);
   InterlockedExchange64(&smxWorker->acceptedId,id);
   previous=id;double begin=workerQpc();double gpu=0;
   InterlockedExchange(&smxWorker->stage,1); winrt::check_hresult(c4->Wait(inputFence.Get(),secondSerial));
   const bool consecutive=cachedSecondSerial!=0 && cachedSecondSerial==firstSerial;
   if(consecutive){first.Swap(second);++reusedInputs;}
   {
    InterlockedExchange(&smxWorker->stage,2); auto a=bridge.access948(first.Get(),c.Get()),b=bridge.access948(second.Get(),c.Get());
    if(!a||!b)throw std::runtime_error("Native input leases unavailable");
    InterlockedExchange(&smxWorker->stage,3); if(!consecutive&&!copyNative(first.Get(),src[firstSlot].Get()))blit.draw(first.Get(),src[firstSlot].Get(),false);
    if(!copyNative(second.Get(),src[secondSlot].Get()))blit.draw(second.Get(),src[secondSlot].Get(),false);
    a->signal();b->signal();c->Flush();
   }
   cachedSecondSerial=secondSerial;
   unsigned order[3]={count==3?1u:0u,0u,2u};unsigned phases[3]={0u,5u,3u};
   for(unsigned step=0;step<count;step++){
    unsigned i=order[step];
    if(smxWorkerStop())throw std::runtime_error("Stop before next unstarted generated phase");
    InterlockedExchange(&smxWorker->stage,4); bridge.setDirectPair(first.Get(),second.Get());bridge.setDirectOutput(generated[i].Get());bridge.setPairKeys943(firstSerial,secondSerial);
    bridge.selectFfxTarget(i,step+1==count?id:0);
    bridge.setWarpPhase1093(phases[step]);bridge.submit905(0);InterlockedExchange(&smxWorker->stage,5); gpu+=bridge.finish905(0);
   }
   bridge.setWarpPhase1093(0);
   // No access to host-owned request descriptors after acquiring the ticket.
   // Retirement can lag the GPU fence, including while the next ticket is already in the mailbox.
   InterlockedExchange(&smxWorker->stage,9);
   smxWorker->gpuMs=gpu;smxWorker->workerMs=(workerQpc()-begin)*1000;
   InterlockedExchange64(&smxWorker->retiredId,id);
   InterlockedExchange(&smxWorker->busy,0);
  }
  smx_log_fprintf989(stderr,"FFX_XMX_INPUT_REUSE hits=%llu\n",(unsigned long long)reusedInputs);
  InterlockedExchange(&smxWorker->stopped,1);return 0;
 }catch(const std::exception&e){
  strncpy_s(smxWorker->error,sizeof(smxWorker->error),e.what(),_TRUNCATE);InterlockedExchange(&smxWorker->status,-1);
  InterlockedExchange(&smxWorker->busy,0);SetEvent(ipcHandle(smxWorker->doneEvent));SetEvent(ipcHandle(smxWorker->readyEvent));return 92;
 }
}
static int smxWorkerMain(const wchar_t*command){
 const wchar_t*value=wcsstr(command,L"--smx-worker=");if(!value)return 90;
 uint64_t map=_wcstoui64(value+13,nullptr,16);
 smxWorker=static_cast<SmxIpc*>(MapViewOfFile(ipcHandle(map),FILE_MAP_ALL_ACCESS,0,0,sizeof(SmxIpc)));
 if(!smxWorker||smxWorker->magic!=SMX_IPC_MAGIC||smxWorker->version!=2||smxWorker->bytes!=sizeof(SmxIpc)||smxWorker->width<16||smxWorker->height<16)return 91;
 smxParent=OpenProcess(SYNCHRONIZE,FALSE,smxWorker->parentPid);if(!smxParent)return 91;
 if(smx_graph_extent830(smxWorker->width,smxWorker->height))return 91;
 char name[]="smx-native-worker",file[]="graph1047-av-broadcast.bin",runs[]="1";char*args[]={name,file,runs};
 return smx_graph_main(3,args);
}

