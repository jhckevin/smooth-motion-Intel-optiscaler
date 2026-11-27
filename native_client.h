#pragma once
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <filesystem>
#include <map>
#include <vector>
#include <array>
#include <mutex>
#include <atomic>
#include <stdexcept>
#include <cstdio>
#include <cstring>
#include "smx_ipc.h"
#include "completion_issue.h"
#include "trace1122.hpp"
namespace smx {
using Microsoft::WRL::ComPtr;
namespace fs=std::filesystem;
inline void hr(HRESULT v){if(FAILED(v))throw std::runtime_error("D3D operation failed: "+std::to_string((long)v));}
inline double qpc(){LARGE_INTEGER q,f;QueryPerformanceCounter(&q);QueryPerformanceFrequency(&f);return double(q.QuadPart)/f.QuadPart;}
struct Handle {
 HANDLE h=nullptr;Handle()=default;Handle(const Handle&)=delete;Handle&operator=(const Handle&)=delete;
 ~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
};
inline bool sdr(DXGI_FORMAT f){return f==DXGI_FORMAT_B8G8R8A8_UNORM||f==DXGI_FORMAT_R8G8B8A8_UNORM;}
inline void transition(ID3D12GraphicsCommandList*c,ID3D12Resource*r,D3D12_RESOURCE_STATES from,D3D12_RESOURCE_STATES to){
 if(from==to)return;D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,from,to};c->ResourceBarrier(1,&b);
}
struct Capture {
 ComPtr<ID3D12Resource>texture,sourceLease;
 ComPtr<ID3D12CommandAllocator>alloc;ComPtr<ID3D12GraphicsCommandList>list;
 Handle shared;uint64_t serial=0,frame=0,retire=0,readRequest=0;double sourceCpu=0;
};
class Client {
 std::recursive_mutex mutex;
 ComPtr<ID3D12Device>device;ComPtr<ID3D12CommandQueue>queue;
 ComPtr<ID3D12Fence>inputFence,outputFence,consumerFence;Handle inputHandle,outputHandle,event;
 Capture slots[SMX_SLOTS];ComPtr<ID3D12Resource>outs[3];Handle outputHandles[3];
 Handle mapping,request,done,stop,ready,process,job;
 SmxIpc*p=nullptr;std::atomic<bool> poisoned{false};bool failureRecorded=false;uint64_t sequence=0,lastRequest=0,resetMin=0;
 std::map<uint64_t,uint64_t> consumerRetire;uint64_t consumerSerial=0,lastOutputFrame=UINT64_MAX;bool wasReset=false;DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;UINT width=0,height=0;fs::path root,run;
 Handle gpuReady;std::unique_ptr<TraceStream> trace;
 FILE*log=nullptr;unsigned logRows=0;
 bool waitFence(ID3D12Fence*f,uint64_t v,DWORD ms){
  if(f->GetCompletedValue()==UINT64_MAX)throw std::runtime_error("device removed");
  if(f->GetCompletedValue()>=v)return true;
  hr(f->SetEventOnCompletion(v,event.h));return WaitForSingleObject(event.h,ms)==WAIT_OBJECT_0;
 }
 HANDLE share(ID3D12DeviceChild*r){SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};HANDLE h=nullptr;hr(device->CreateSharedHandle(r,&sa,GENERIC_ALL,nullptr,&h));return h;}
 void image(ComPtr<ID3D12Resource>&r,bool output){
  D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;
  D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=width;d.Height=height;d.DepthOrArraySize=d.MipLevels=1;d.Format=format;d.SampleDesc.Count=1;d.Flags=D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS|D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
  hr(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_SHARED,&d,D3D12_RESOURCE_STATE_COMMON,nullptr,IID_PPV_ARGS(&r)));
 }
 std::vector<wchar_t> environment(){
  std::map<std::wstring,std::wstring> vars;
  auto*e=GetEnvironmentStringsW();for(auto*s=e;s&&*s;s+=wcslen(s)+1){
   std::wstring v(s);auto n=v.find(L'=',v[0]==L'='?1:0);if(n!=std::wstring::npos&&_wcsnicmp(v.c_str(),L"SMX_",4))vars[v.substr(0,n)]=v.substr(n+1);
  }if(e)FreeEnvironmentStringsW(e);
  const wchar_t*enabled[]={L"SMX_ALLOW_NUMERIC_DIFF",L"SMX_PRIVATE_GRAPH",L"SMX_DEPENDENCY_BARRIERS",L"SMX_FUSE842",L"SMX_PIPELINE905",L"SMX_DIRECT_OUTPUT",L"SMX_DIRECT_ORIGINALS",L"SMX_SOURCE_SRV",L"SMX_NATIVE_DOWNSCALE"};
  for(auto*k:enabled)vars[k]=L"1";
  vars[L"SMX_NPU_MODE999"]=L"gpu";vars[L"SMX_XMX_MULTI_NATIVE"]=L"1";vars[L"SMX_QUEUE_INDEX"]=L"0";vars[L"SMX_QUEUE_PRIORITY"]=L"medium";
  vars[L"SMX_WARP_FLAVOR"]=L"native-flow";vars[L"SMX_MANIFEST"]=L"graph1047-av-broadcast.bin";
  vars[L"SMX_NATIVE_SHADERS969"]=(run/L"shaders").wstring();
  vars[L"SMX_PIPELINE_CACHE_DIR"]=(root/L"runtime"/L"pipeline-cache").wstring();
  std::vector<wchar_t>out;for(auto&[k,v]:vars){auto t=k+L"="+v;out.insert(out.end(),t.begin(),t.end());out.push_back(0);}out.push_back(0);return out;
 }
 void fail(const char*why){
  poisoned=true;
  if(failureRecorded)return;
  failureRecorded=true;
  if(log){fprintf(log,"{\"event\":\"FAILSTOP\",\"reason\":\"native pipeline failed; inspect worker error and device removal\",\"qpc\":%.9f}\n",qpc());fflush(log);}
  if(stop.h)SetEvent(stop.h);
  FILE*f=nullptr;_wfopen_s(&f,(root/L"runtime"/L"FAILSTOP.txt").c_str(),L"wb");if(f){fprintf(f,"%s\n",why);fclose(f);}
 }
 void launch(){
  if(fs::exists(root/L"runtime"/L"FAILSTOP.txt"))throw std::runtime_error("persistent FAILSTOP exists; no automatic retry");
  run=root/L"runtime"/L"runs"/(std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
  fs::create_directories(run);
  auto seed=root/L"runtime"/L"model-seed";if(!fs::exists(seed/L"graph1047-av-broadcast.bin"))throw std::runtime_error("verified XMX model assets missing");
  fs::copy(seed,run,fs::copy_options::recursive|fs::copy_options::overwrite_existing);
  _wfopen_s(&log,(run/L"native-link.jsonl").c_str(),L"wb");
  if(log)trace=std::make_unique<TraceStream>(log);
  SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
  mapping.h=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(SmxIpc),nullptr);
  request.h=CreateEventW(&sa,FALSE,FALSE,nullptr);done.h=CreateEventW(&sa,TRUE,FALSE,nullptr);
  stop.h=CreateEventW(&sa,TRUE,FALSE,nullptr);ready.h=CreateEventW(&sa,TRUE,FALSE,nullptr);
  event.h=CreateEventW(nullptr,FALSE,FALSE,nullptr);gpuReady.h=CreateEventW(nullptr,FALSE,FALSE,nullptr);
  if(!mapping.h||!request.h||!done.h||!stop.h||!ready.h||!event.h||!gpuReady.h)throw std::runtime_error("IPC handle creation failed");
  p=(SmxIpc*)MapViewOfFile(mapping.h,FILE_MAP_ALL_ACCESS,0,0,sizeof(SmxIpc));if(!p)throw std::runtime_error("IPC mapping failed");
  *p={};p->magic=SMX_IPC_MAGIC;p->version=2;p->bytes=sizeof(SmxIpc);p->width=width;p->height=height;p->sourceFormat=p->outputFormat=format;p->parentPid=GetCurrentProcessId();p->adapter=device->GetAdapterLuid();
  Handle workerLog,workerStdin;workerLog.h=CreateFileW((run/L"worker-engine.log").c_str(),GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);workerStdin.h=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
  if(workerLog.h==INVALID_HANDLE_VALUE||workerStdin.h==INVALID_HANDLE_VALUE)throw std::runtime_error("worker direct log handles failed");
  std::vector<HANDLE> inherited{mapping.h,request.h,done.h,stop.h,ready.h,inputHandle.h,outputHandle.h,workerLog.h,workerStdin.h};
  for(unsigned i=0;i<SMX_SLOTS;i++){p->input[i]=(uintptr_t)slots[i].shared.h;inherited.push_back(slots[i].shared.h);}
  for(unsigned i=0;i<3;i++){p->output[i]=(uintptr_t)outputHandles[i].h;inherited.push_back(outputHandles[i].h);}
  p->inputFence=(uintptr_t)inputHandle.h;p->outputFence=(uintptr_t)outputHandle.h;
  p->requestEvent=(uintptr_t)request.h;p->doneEvent=(uintptr_t)done.h;p->stopEvent=(uintptr_t)stop.h;p->readyEvent=(uintptr_t)ready.h;
  SIZE_T bytes=0;InitializeProcThreadAttributeList(nullptr,1,0,&bytes);
  std::vector<unsigned char>attrs(bytes);auto*a=(LPPROC_THREAD_ATTRIBUTE_LIST)attrs.data();
  if(!InitializeProcThreadAttributeList(a,1,0,&bytes))throw std::runtime_error("handle allowlist allocation failed");
  if(!UpdateProcThreadAttribute(a,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,inherited.data(),inherited.size()*sizeof(HANDLE),nullptr,nullptr)){DeleteProcThreadAttributeList(a);throw std::runtime_error("handle allowlist update failed");}
  job.h=CreateJobObjectW(nullptr,nullptr);JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit{};limit.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE|JOB_OBJECT_LIMIT_ACTIVE_PROCESS;limit.BasicLimitInformation.ActiveProcessLimit=1;
  if(!job.h||!SetInformationJobObject(job.h,JobObjectExtendedLimitInformation,&limit,sizeof(limit))){DeleteProcThreadAttributeList(a);throw std::runtime_error("worker job limit failed");}
  std::wstring exe=(root/L"runtime"/L"SmoothMotion-XMX-Worker.exe").wstring();wchar_t arg[80];swprintf_s(arg,L" --smx-worker=%llx",(unsigned long long)(uintptr_t)mapping.h);std::wstring cmd=L"\""+exe+L"\""+arg;
  STARTUPINFOEXW si{};si.StartupInfo.cb=sizeof(si);si.StartupInfo.dwFlags=STARTF_USESHOWWINDOW|STARTF_USESTDHANDLES;si.StartupInfo.hStdError=si.StartupInfo.hStdOutput=workerLog.h;si.StartupInfo.hStdInput=workerStdin.h;si.StartupInfo.wShowWindow=SW_HIDE;si.lpAttributeList=a;PROCESS_INFORMATION pi{};auto env=environment();
  BOOL created=CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_SUSPENDED|CREATE_NO_WINDOW|CREATE_UNICODE_ENVIRONMENT|EXTENDED_STARTUPINFO_PRESENT,env.data(),run.c_str(),&si.StartupInfo,&pi);
  DeleteProcThreadAttributeList(a);if(!created)throw std::runtime_error("worker start failed");
  process.h=pi.hProcess;Handle thread;thread.h=pi.hThread;
  if(!AssignProcessToJobObject(job.h,process.h)){TerminateProcess(process.h,95);throw std::runtime_error("worker job assignment failed");}
  ResumeThread(thread.h);
 }
public:
 std::atomic<uint64_t> frameId{0};HWND hwnd=nullptr;
 Client(ID3D12CommandQueue*q,const fs::path&dir):queue(q),root(dir){hr(q->GetDevice(IID_PPV_ARGS(&device)));}
 ~Client(){
  if(stop.h)SetEvent(stop.h);if(process.h&&WaitForSingleObject(process.h,1000)!=WAIT_OBJECT_0&&job.h)TerminateJobObject(job.h,96);
  trace.reset();if(p)UnmapViewOfFile(p);if(log)fclose(log);
 }
 bool valid()const{return !poisoned;}
 bool initialized()const{return p!=nullptr;}
 bool workerFailed(){return p&&(p->status<0||(process.h&&WaitForSingleObject(process.h,0)==WAIT_OBJECT_0));}
 bool workerReady(){return p&&p->ready&&p->status>=0;}
 std::string workerError(){return p?std::string(p->error):std::string("not initialized");}

 void reportFailure(const char*why){std::lock_guard lock(mutex);fail(why);}
 std::shared_ptr<Client> fresh(){auto v=std::make_shared<Client>(queue.Get(),root);v->hwnd=hwnd;v->frameId=frameId.load();return v;}
 void stopForResize(){
  std::lock_guard lock(mutex);poisoned=true;
  if(lastRequest&&!waitFence(outputFence.Get(),lastRequest,100))throw std::runtime_error("resize output fence timeout");
  if(stop.h)SetEvent(stop.h);if(process.h&&WaitForSingleObject(process.h,1000)!=WAIT_OBJECT_0){if(job.h)TerminateJobObject(job.h,97);throw std::runtime_error("resize worker stop timeout");}
 }

 bool foreground()const{HWND fg=GetForegroundWindow();return !hwnd||fg==hwnd||GetAncestor(fg,GA_ROOT)==GetAncestor(hwnd,GA_ROOT);}
 void setup(const D3D12_RESOURCE_DESC&d){
  if(!sdr(d.Format)||d.SampleDesc.Count!=1||d.Width<16||d.Height<16||d.Width*d.Height>3840ull*2160)throw std::runtime_error("unsupported source format, MSAA or bounded pixel capacity");
  width=(UINT)d.Width;height=d.Height;format=d.Format;
  hr(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&consumerFence)));hr(device->CreateFence(0,D3D12_FENCE_FLAG_SHARED,IID_PPV_ARGS(&inputFence)));hr(device->CreateFence(0,D3D12_FENCE_FLAG_SHARED,IID_PPV_ARGS(&outputFence)));
  inputHandle.h=share(inputFence.Get());outputHandle.h=share(outputFence.Get());
  for(auto&s:slots){image(s.texture,false);s.shared.h=share(s.texture.Get());hr(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&s.alloc)));hr(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,s.alloc.Get(),nullptr,IID_PPV_ARGS(&s.list)));hr(s.list->Close());}
  for(unsigned i=0;i<3;i++){image(outs[i],true);outputHandles[i].h=share(outs[i].Get());}
  launch();
 }
 void capture(IDXGISwapChain4*chain,UINT flags){
  std::lock_guard lock(mutex);if(poisoned||(flags&DXGI_PRESENT_TEST)||!foreground())return;
  try{
   ComPtr<ID3D12Resource>bb;hr(chain->GetBuffer(chain->GetCurrentBackBufferIndex(),IID_PPV_ARGS(&bb)));auto d=bb->GetDesc();
   if(!initialized())setup(d);
   if(d.Width!=width||d.Height!=height||d.Format!=format)throw std::runtime_error("resize requires context recreation");
   uint64_t serial=sequence+1;unsigned index=(unsigned)(serial%SMX_SLOTS);auto&s=slots[index];
   if(s.serial&&!waitFence(inputFence.Get(),s.serial,100))throw std::runtime_error("snapshot allocator fence timeout");
   if(s.readRequest&&!waitFence(outputFence.Get(),s.readRequest,100))throw std::runtime_error("source consumer GPU fence timeout");
   hr(s.alloc->Reset());hr(s.list->Reset(s.alloc.Get(),nullptr));
   transition(s.list.Get(),bb.Get(),D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_COPY_SOURCE);
   transition(s.list.Get(),s.texture.Get(),D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_COPY_DEST);
   s.list->CopyResource(s.texture.Get(),bb.Get());
   transition(s.list.Get(),s.texture.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_COMMON);
   transition(s.list.Get(),bb.Get(),D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_PRESENT);hr(s.list->Close());
   ID3D12CommandList*lists[]={s.list.Get()};queue->ExecuteCommandLists(1,lists);hr(queue->Signal(inputFence.Get(),serial));
   s.serial=serial;s.frame=frameId;s.sourceCpu=qpc();s.sourceLease=bb;sequence=serial;
  }catch(const std::exception&e){fail(e.what());}
 }
 void afterPresent(uint64_t frame){
  std::lock_guard lock(mutex);
  if(consumerFence){uint64_t v=++consumerSerial;hr(queue->Signal(consumerFence.Get(),v));consumerRetire[frame]=v;while(consumerRetire.size()>32)consumerRetire.erase(consumerRetire.begin());}
  for(auto&s:slots)if(s.serial&&inputFence&&inputFence->GetCompletedValue()>=s.serial)s.sourceLease.Reset();
 }
 void drain(){
  std::lock_guard lock(mutex);if(inputFence&&sequence&&!waitFence(inputFence.Get(),sequence,100))throw std::runtime_error("native capture drain timeout");
  for(auto&s:slots)s.sourceLease.Reset();
 }
 bool generate(uint64_t id,bool reset,unsigned count,ID3D12GraphicsCommandList*cmd,ID3D12Resource*output[3],const D3D12_RESOURCE_STATES state[3]){
  std::lock_guard lock(mutex);
  if(poisoned||!p||!cmd||!foreground())return false;
  if(!p->ready){if(p->status<0||WaitForSingleObject(process.h,0)==WAIT_OBJECT_0)fail("worker failed before ready");return false;}
  Capture*a=nullptr,*b=nullptr;
  for(auto&s:slots)if(s.serial&&s.frame==id&&(!b||s.serial>b->serial))b=&s;
  if(!b)return false;
  if(reset&&!wasReset)resetMin=b->serial;wasReset=reset;
  for(auto&s:slots)if(s.serial+1==b->serial&&s.serial>=resetMin&&s.frame+1==b->frame)a=&s;
  if(!a)return false;
  if(count!=1&&count!=3)throw std::runtime_error("only 2x/4x model counts supported");
  for(unsigned i=0;i<count;i++){if(!output[i])throw std::runtime_error("missing generated destination");auto d=output[i]->GetDesc();if(d.Width!=width||d.Height!=height||d.Format!=format)throw std::runtime_error("output native dimensions/format mismatch");}
  if(lastOutputFrame!=UINT64_MAX){auto i=consumerRetire.find(lastOutputFrame);if(i==consumerRetire.end())return false;if(!waitFence(consumerFence.Get(),i->second,100)){fail("generated destination retirement timeout");return false;}}
  p->requestId=++lastRequest;a->readRequest=b->readRequest=lastRequest;p->frameId=id;p->firstSerial=a->serial;p->secondSerial=b->serial;p->firstSlot=(unsigned)(a-slots);p->secondSlot=(unsigned)(b-slots);p->generatedCount=count;
  // Register before posting. The last Vulkan output pass signals this value on the shared D3D12 fence.
  // CPU retirement is deliberately independent; only one new mailbox generation can be outstanding.
  hr(outputFence->SetEventOnCompletion(lastRequest,gpuReady.h));
  double begin=qpc();if(!SetEvent(request.h)){fail("request event failed");return false;}
  HANDLE waits[]={process.h,done.h,gpuReady.h};DWORD wake=WaitForMultipleObjects(3,waits,FALSE,100);
  DWORD waitError=wake==WAIT_FAILED?GetLastError():0;
  auto accepted=uint64_t(InterlockedCompareExchange64(&p->acceptedId,0,0));
  auto retired=uint64_t(InterlockedCompareExchange64(&p->retiredId,0,0));
  auto value=outputFence->GetCompletedValue();
  if(const char* issue=outputIssue(wake,p->status,accepted,value,lastRequest)){
   DWORD exitCode=0;GetExitCodeProcess(process.h,&exitCode);
   char detail[1024]{};
   snprintf(detail,sizeof(detail),"%s stage=%s request=%llu retired=%llu frame=%llu wait=%lu winerr=%lu status=%ld busy=%ld exit=%lu elapsed_ms=%.3f device_hr=0x%08lx input_fence=%llu output_fence=%llu worker_error=%.400s",
    issue,stageName(p->stage),(unsigned long long)lastRequest,(unsigned long long)retired,(unsigned long long)id,wake,waitError,p->status,p->busy,exitCode,(qpc()-begin)*1000,
    (unsigned long)device->GetDeviceRemovedReason(),(unsigned long long)inputFence->GetCompletedValue(),(unsigned long long)outputFence->GetCompletedValue(),p->status<0?p->error:"");
   if(log){fprintf(log,"{\"event\":\"completion_fault\",\"kind\":\"%s\",\"stage\":\"%s\",\"request\":%llu,\"frame\":%llu,\"wait\":%lu,\"qpc\":%.9f}\n",issue,stageName(p->stage),(unsigned long long)lastRequest,(unsigned long long)id,wake,qpc());fflush(log);}
   fail(detail);return false;
  }

  for(unsigned i=0;i<count;i++){
   transition(cmd,outs[i].Get(),D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_COPY_SOURCE);
   transition(cmd,output[i],state[i],D3D12_RESOURCE_STATE_COPY_DEST);cmd->CopyResource(output[i],outs[i].Get());
   transition(cmd,output[i],D3D12_RESOURCE_STATE_COPY_DEST,state[i]);transition(cmd,outs[i].Get(),D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_COMMON);
  }
  lastOutputFrame=id;
  if(trace && logRows++<100000)trace->push({TraceRow::generated,id,lastRequest,count,retired,(qpc()-begin)*1000});
  return true;
 }
};
}
