#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "swapchain_proxy.h"
#include "ffx-include/ffx_api.h"
#include "ffx-include/ffx_framegeneration.h"
#include "ffx-include/dx12/ffx_api_dx12.h"
#include <unordered_map>
#include "smx_stats.h"
namespace {
HMODULE selfModule=nullptr,realModule=nullptr;
std::once_flag loadOnce;
PfnFfxCreateContext createReal=nullptr;PfnFfxDestroyContext destroyReal=nullptr;
PfnFfxConfigure configureReal=nullptr;PfnFfxQuery queryReal=nullptr;PfnFfxDispatch dispatchReal=nullptr;
std::mutex globalMutex;
std::atomic<uint64_t> nSwap{},nFG{},nCfg{},nPrepare{},nDispatch{},nCallback{},nRequest{},nGenerated{},nSkip{},nUnsupported{};
struct Record {bool fg=false;smx::ComPtr<smx::Swapchain>proxy;std::shared_ptr<smx::Client>client;bool enabled=false,inCallback=false;ffxContext native=nullptr;FfxApiFrameGenerationDispatchFunc callerCallback=nullptr;void*callerUser=nullptr;uint64_t actualFrame=0;unsigned actualCount=0;std::recursive_mutex lock;};
std::unordered_map<ffxContext,std::shared_ptr<Record>> contexts;
ffxReturnCode_t nativeCallback(ffxDispatchDescFrameGeneration*params,void*user){
 ++nCallback;auto*r=static_cast<Record*>(user);if(!r||!params)return FFX_API_RETURN_ERROR_PARAMETER;
 std::lock_guard lock(r->lock);r->actualFrame=params->frameID;r->actualCount=0;r->inCallback=true;
 ffxReturnCode_t result=FFX_API_RETURN_ERROR_RUNTIME_ERROR;
 try{result=r->callerCallback?r->callerCallback(params,r->callerUser):ffxDispatch(&r->native,&params->header);}catch(...){result=FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
 r->inCallback=false;
 if(result!=FFX_API_RETURN_OK)params->numGeneratedFrames=0;else if(r->actualFrame==params->frameID)params->numGeneratedFrames=r->actualCount;
 return result;
}

std::unordered_map<void*,smx::Swapchain*>proxies;
smx::fs::path root(){
 wchar_t p[32768];DWORD n=GetModuleFileNameW(selfModule,p,32768);if(!n||n>=32768)throw std::runtime_error("provider path invalid");return smx::fs::path(p).parent_path();
}
void load(){
 std::call_once(loadOnce,[]{
  auto p=root()/L"ffx-pacing-original.dll";
  realModule=LoadLibraryExW(p.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  if(!realModule)throw std::runtime_error("original signed/licensed FFX pacing DLL missing");
  createReal=(PfnFfxCreateContext)GetProcAddress(realModule,"ffxCreateContext");destroyReal=(PfnFfxDestroyContext)GetProcAddress(realModule,"ffxDestroyContext");
  configureReal=(PfnFfxConfigure)GetProcAddress(realModule,"ffxConfigure");queryReal=(PfnFfxQuery)GetProcAddress(realModule,"ffxQuery");dispatchReal=(PfnFfxDispatch)GetProcAddress(realModule,"ffxDispatch");
  if(!createReal||!destroyReal||!configureReal||!queryReal||!dispatchReal)throw std::runtime_error("FFX export set invalid");
 });
}
std::shared_ptr<Record> record(ffxContext*p){
 if(!p)return {};std::lock_guard lock(globalMutex);auto i=contexts.find(*p);return i==contexts.end()?std::shared_ptr<Record>{}:i->second;
}
D3D12_RESOURCE_STATES state(uint32_t v){
 unsigned out=0;
 if(v&FFX_API_RESOURCE_STATE_UNORDERED_ACCESS)out|=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
 if(v&FFX_API_RESOURCE_STATE_COMPUTE_READ)out|=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
 if(v&FFX_API_RESOURCE_STATE_PIXEL_READ)out|=D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
 if(v&FFX_API_RESOURCE_STATE_COPY_SRC)out|=D3D12_RESOURCE_STATE_COPY_SOURCE;
 if(v&FFX_API_RESOURCE_STATE_COPY_DEST)out|=D3D12_RESOURCE_STATE_COPY_DEST;
 if(v&FFX_API_RESOURCE_STATE_INDIRECT_ARGUMENT)out|=D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT;
 if(v&FFX_API_RESOURCE_STATE_RENDER_TARGET)out|=D3D12_RESOURCE_STATE_RENDER_TARGET;
 return D3D12_RESOURCE_STATES(out);
}
void failure(const char*operation){
 try{FILE*f=nullptr;auto path=root()/L"provider-error.log";_wfopen_s(&f,path.c_str(),L"ab");if(f){fprintf(f,"%.9f %s failed; no silent FSR model dispatch\n",smx::qpc(),operation);fclose(f);}}catch(...){}
}
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID){if(why==DLL_PROCESS_ATTACH){selfModule=h;DisableThreadLibraryCalls(h);}return TRUE;}
extern "C" __declspec(dllexport) const char* SmxGetCapabilities(){
 return "{\"backend\":\"Smooth Motion Intel XMX R1116 FP16\",\"native_game_swapchain\":true,\"desktop_capture\":false,\"provider_abi\":\"FFX DX12\",\"model_counts\":[1,3],\"pacing_counts\":[1],\"four_times_native_pacing_verified\":false,\"HDR\":false,\"validated_for_release\":false}";
}
extern "C" ffxReturnCode_t ffxCreateContext(ffxContext*ctx,ffxCreateContextDescHeader*desc,const ffxAllocationCallbacks*mem){
 try{
  if(!ctx||!desc)return FFX_API_RETURN_ERROR_PARAMETER;load();
  IDXGISwapChain4**sc=nullptr;ID3D12CommandQueue*q=nullptr;
  if(desc->type==FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_NEW_DX12){auto*d=(ffxCreateContextDescFrameGenerationSwapChainNewDX12*)desc;sc=d->swapchain;q=d->gameQueue;}
  else if(desc->type==FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_FOR_HWND_DX12){auto*d=(ffxCreateContextDescFrameGenerationSwapChainForHwndDX12*)desc;sc=d->swapchain;q=d->gameQueue;}
  else if(desc->type==FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_WRAP_DX12){auto*d=(ffxCreateContextDescFrameGenerationSwapChainWrapDX12*)desc;sc=d->swapchain;q=d->gameQueue;}
  auto result=createReal(ctx,desc,mem);if(result!=FFX_API_RETURN_OK)return result;
  std::shared_ptr<Record>r;smx::Swapchain*installed=nullptr;
  try{
  r=std::make_shared<Record>();r->native=*ctx;r->fg=desc->type==FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION;if(r->fg)++nFG;
  if(sc&&q&&*sc){
   ++nSwap;auto*p=new smx::Swapchain(*sc,q,root());installed=p;(*sc)->Release();*sc=p;r->proxy.Attach(p);p->AddRef();
   std::lock_guard lock(globalMutex);proxies[p]=p;proxies[p->real.Get()]=p;
  }
  {std::lock_guard lock(globalMutex);contexts[*ctx]=r;}return FFX_API_RETURN_OK;
  }catch(...){
   if(installed){std::lock_guard lock(globalMutex);proxies.erase(installed);proxies.erase(installed->real.Get());if(sc&&*sc==installed){(*sc)->Release();*sc=nullptr;}}
   destroyReal(ctx,mem);throw;
  }
 }catch(...){failure("create");return FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
}
extern "C" ffxReturnCode_t ffxDestroyContext(ffxContext*ctx,const ffxAllocationCallbacks*mem){
 try{
  load();auto r=record(ctx);if(r){std::lock_guard lock(r->lock);if(r->client){r->enabled=false;r->client.reset();}}
  ffxContext key=ctx?*ctx:nullptr;auto result=destroyReal(ctx,mem);
  if(result==FFX_API_RETURN_OK){std::lock_guard lock(globalMutex);auto i=contexts.find(key);if(i!=contexts.end()){auto p=i->second->proxy;if(p){proxies.erase(p.Get());proxies.erase(p->real.Get());}contexts.erase(i);}}return result;
 }catch(...){failure("destroy");return FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
}
extern "C" ffxReturnCode_t ffxConfigure(ffxContext*ctx,const ffxConfigureDescHeader*desc){
 try{
  if(!desc)return FFX_API_RETURN_ERROR_PARAMETER;load();auto r=record(ctx);
  if(r&&r->fg&&desc->type==FFX_API_CONFIGURE_DESC_TYPE_FRAMEGENERATION){
   ++nCfg;auto cfg=*(const ffxConfigureDescFrameGeneration*)desc;
   std::lock_guard lock(r->lock);
   smx::Swapchain*p=nullptr;{std::lock_guard g(globalMutex);auto i=proxies.find(cfg.swapChain);if(i!=proxies.end())p=i->second;}
   if(!p)return FFX_API_RETURN_ERROR_PARAMETER;
   r->callerCallback=cfg.frameGenerationCallback;r->callerUser=cfg.frameGenerationCallbackUserContext;
   cfg.frameGenerationCallback=&nativeCallback;cfg.frameGenerationCallbackUserContext=r.get();
   r->client=p->client.load();r->client->frameId=cfg.frameID;r->enabled=cfg.frameGenerationEnabled;
   cfg.swapChain=p->real.Get();cfg.frameGenerationEnabled=cfg.frameGenerationEnabled&&r->client->foreground()&&r->client->valid();
   if(!r->client->initialized())cfg.onlyPresentGenerated=false;
   p->fgEnabled.store(cfg.frameGenerationEnabled&&r->client->initialized());
   // The original context configures callbacks/pacing, but dispatch below never runs its optical flow/model.
   return configureReal(ctx,&cfg.header);
  }
  return configureReal(ctx,desc);
 }catch(...){failure("configure");return FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
}
extern "C" ffxReturnCode_t ffxQuery(ffxContext*ctx,ffxQueryDescHeader*desc){
 try{
  if(!desc)return FFX_API_RETURN_ERROR_PARAMETER;load();uint64_t capacity=desc->type==FFX_API_QUERY_DESC_TYPE_GET_VERSIONS&&((ffxQueryDescGetVersions*)desc)->outputCount?*((ffxQueryDescGetVersions*)desc)->outputCount:0;auto result=queryReal(ctx,desc);auto r=record(ctx);
  if(result==FFX_API_RETURN_OK&&desc->type==FFX_API_QUERY_DESC_TYPE_GET_VERSIONS){
   auto*q=(ffxQueryDescGetVersions*)desc;if(q->createDescType==FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION&&q->versionNames&&q->outputCount)for(uint64_t i=0;i<std::min(capacity,*q->outputCount);i++)q->versionNames[i]="3.1.6 (Smooth Motion Intel XMX FP16; FFX pacing only)";
  }
  if(result==FFX_API_RETURN_OK&&r&&r->fg&&desc->type==FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION){
   ((ffxQueryGetProviderVersion*)desc)->versionName="3.1.6 (Smooth Motion Intel XMX FP16; FFX pacing only)";
  }
  return result;
 }catch(...){failure("query");return FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
}
extern "C" ffxReturnCode_t ffxDispatch(ffxContext*ctx,const ffxDispatchDescHeader*desc){
 try{
  if(!desc)return FFX_API_RETURN_ERROR_PARAMETER;load();auto r=record(ctx);
  if(!r||!r->fg){if((desc->type&FFX_API_EFFECT_MASK)==FFX_API_EFFECT_ID_FRAMEGENERATION)return FFX_API_RETURN_NO_PROVIDER;return dispatchReal(ctx,desc);}
  std::lock_guard lock(r->lock);
  if(desc->type==FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION_PREPARE){
   ++nPrepare;
   // Depth, camera, jitter and motion vectors remain host inputs; this RGB-only model does not consume them.
   return FFX_API_RETURN_OK;
  }
  if(desc->type==FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION){
   ++nDispatch;auto local=*(const ffxDispatchDescFrameGeneration*)desc;auto*d=&local;r->actualFrame=d->frameID;r->actualCount=0;
   unsigned count=d->numGeneratedFrames;if(count==0)return FFX_API_RETURN_OK;if(count!=1&&count!=3)return FFX_API_RETURN_ERROR_PARAMETER;
   if(r->client && (!r->client->valid() || r->client->workerFailed()))return FFX_API_RETURN_ERROR_RUNTIME_ERROR;
   if(!r->enabled||!r->client){return r->inCallback?FFX_API_RETURN_OK:FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
   auto src=(ID3D12Resource*)d->presentColor.resource;if(!src){return FFX_API_RETURN_ERROR_PARAMETER;}auto sd=src->GetDesc();
   if(!smx::sdr(sd.Format)||d->backbufferTransferFunction!=FFX_API_BACKBUFFER_TRANSFER_FUNCTION_SRGB){
    return FFX_API_RETURN_ERROR_PARAMETER;
   }
   const auto&rect=d->generationRect;
   if(rect.left||rect.top||(rect.width&&rect.width!=sd.Width)||(rect.height&&rect.height!=sd.Height)){return FFX_API_RETURN_ERROR_PARAMETER;}
   ID3D12Resource*out[3]{};D3D12_RESOURCE_STATES states[3]{};
   for(unsigned i=0;i<count;i++){out[i]=(ID3D12Resource*)d->outputs[i].resource;states[i]=state(d->outputs[i].state);}
   bool ok=r->client->generate(d->frameID,d->reset,count,(ID3D12GraphicsCommandList*)d->commandList,out,states);
   if(!ok){if(!r->client->valid()||r->client->workerFailed())return FFX_API_RETURN_ERROR_RUNTIME_ERROR;
    ++nSkip;return r->inCallback?FFX_API_RETURN_OK:FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
   r->actualCount=count;++nRequest;nGenerated+=count;return FFX_API_RETURN_OK;
  }
  ++nUnsupported;return FFX_API_RETURN_ERROR_UNKNOWN_DESCTYPE;
 }catch(...){failure("dispatch");return FFX_API_RETURN_ERROR_RUNTIME_ERROR;}
}


extern "C" __declspec(dllexport) uint32_t SmxReadStats(SmxProviderStats*out,uint32_t size){
 if(!out||size!=sizeof(*out))return 6;SmxProviderStats v{};v.bytes=sizeof(v);v.version=1;
 v.swapchains_created=nSwap;v.fg_contexts_created=nFG;v.configured=nCfg;v.prepare_skipped=nPrepare;v.dispatch_calls=nDispatch;v.callback_calls=nCallback;v.requests_recorded=nRequest;v.generated_frames_recorded=nGenerated;v.unstarted_skips=nSkip;v.unsupported_dispatches=nUnsupported;
 {std::lock_guard lock(globalMutex);for(auto&[p,r]:contexts)if(r->proxy){auto c=r->proxy->client.load();if(c->workerReady())++v.ready_clients;if(c->workerFailed()||!c->valid())++v.failed_clients;}}
 *out=v;return 0;
}
