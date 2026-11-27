#include "ipm_cpu1069.hpp"
#include <array>
#include "presentation_identity1041.hpp"
#include <d3d11_4.h>
#pragma once
#include <presentation.h>
#include <dcomp.h>
#include <vector>
#include <deque>
#include <set>
#include <limits>
#include <cmath>
// Own-process presentation backend. No global timing, display, VRR, or security changes.
class ScheduledPresenter871 {
 struct HostRow1041 {int64_t qpc;UINT64 id,retired;uintptr_t buffer,texture;UINT index,event;int available;LUID luid;UINT source;UINT64 displayed,duration;HRESULT hr;int bindingKnown;};
 std::array<HostRow1041,4096>hostRows1041{};size_t hostUsed1041=0;uint64_t hostTruncated1041=0;
 PresentBindings1041 bindings1041;bool hostEnabled1041=false;winrt::com_ptr<ID3D11Fence> retiring1041;
 void hostRecord1041(UINT event,UINT64 id,int available=-1,LUID luid={},UINT source=0,UINT64 displayed=0,UINT64 duration=0,HRESULT hr=S_OK,UINT selectedIndex1041=UINT_MAX){
  if(!hostEnabled1041)return;UINT64 retired=retiring1041?smx1069::call(smx1069::RetiringValue,(uintptr_t)retiring1041.get(),id,0,0,[&]{return retiring1041->GetCompletedValue();}):0;
  LARGE_INTEGER q{};QueryPerformanceCounter(&q);

  UINT index1041=selectedIndex1041==UINT_MAX?current_:selectedIndex1041;const bool indexKnown1041=index1041<buffers_.size();
  uintptr_t b1041=indexKnown1041?(uintptr_t)buffers_[index1041].buffer.get():0,t1041=indexKnown1041?(uintptr_t)buffers_[index1041].texture.get():0;int known1041=indexKnown1041?1:0;
  if(event==2)bindings1041.bind(id,index1041,b1041,t1041);
  if(event==3){if(auto*binding1041=bindings1041.find(id)){index1041=binding1041->index;b1041=binding1041->buffer;t1041=binding1041->texture;known1041=1;}else{index1041=UINT_MAX;b1041=t1041=0;known1041=0;}}
  if(hostUsed1041<hostRows1041.size())hostRows1041[hostUsed1041++]={q.QuadPart,id,retired,b1041,t1041,index1041,event,available,luid,source,displayed,duration,hr,known1041};else ++hostTruncated1041;
  if(retiring1041&&retired==UINT64_MAX)throw std::runtime_error("R1041 presentation retiring fence invalid; fail stop, no retry");
 }
 void flushHost1041()noexcept{
  if(!hostEnabled1041)return;LARGE_INTEGER f{};QueryPerformanceFrequency(&f);
  if(FILE*out=fopen("app-presentation1041.csv","wb")){
   fprintf(out,"qpc_ticks,qpc_frequency,event,present_id,buffer_index,buffer_identity,texture_identity,IsAvailable,retiring_fence_value,adapter_luid_high,adapter_luid_low,source_id,displayed_raw100ns,duration_raw100ns,hr,binding_known\n");

   for(size_t n=0;n<hostUsed1041;n++){const auto&r=hostRows1041[n];fprintf(out,"%lld,%lld,%u,%llu,%u,%llu,%llu,%d,%llu,%ld,%lu,%u,%llu,%llu,%ld,%d\n",(long long)r.qpc,(long long)f.QuadPart,r.event,(unsigned long long)r.id,r.index,(unsigned long long)r.buffer,(unsigned long long)r.texture,r.available,(unsigned long long)r.retired,long(r.luid.HighPart),r.luid.LowPart,r.source,(unsigned long long)r.displayed,(unsigned long long)r.duration,long(r.hr),r.bindingKnown);}fclose(out);
  }
  if(FILE*out=fopen("app-presentation1041-summary.json","wb")){fprintf(out,R"({"rows":%llu,"truncated":%llu,"retiring_fence_supported":%s,"extra_GPU_commands":0,"extra_GPU_queries":0,"extra_waits":0,"available_event_consumed":false,"physical_FPS_acceptance":false})",(unsigned long long)hostUsed1041,(unsigned long long)hostTruncated1041,retiring1041?"true":"false");fclose(out);}
 }

 using Texture=winrt::com_ptr<ID3D11Texture2D>;
 struct Handle{HANDLE value=nullptr;~Handle(){if(value)CloseHandle(value);}Handle()=default;Handle(const Handle&)=delete;};
 struct Buffer{Texture texture;winrt::com_ptr<IPresentationBuffer> buffer;std::unique_ptr<Handle> ready;};
 struct Submission{UINT64 id;bool generated;double source,target,submit;};
 struct CopyPending{UINT64 id;double submitted;winrt::com_ptr<ID3D11Query> query;std::shared_ptr<void> lease;};
 std::deque<CopyPending> copies_;std::vector<winrt::com_ptr<ID3D11Query>> freeQueries876_;std::shared_ptr<void> copyLease876_;UINT64 retired876_=0;size_t peakCopies876_=0;winrt::com_ptr<ID3D11Device> device_;winrt::com_ptr<ID3D11DeviceContext> context_;winrt::com_ptr<ID3D11Query> copyQuery_;double copySubmit_=0;
 struct Pending{UINT64 id,frame;COMPOSITION_TARGET_ID target;double firstSeen;};
 winrt::com_ptr<IPresentationFactory> factory_;
 winrt::com_ptr<IPresentationManager> manager_;
 winrt::com_ptr<IPresentationSurface> surface_;
 Handle surfaceHandle_,lost_,statistics_;
 std::vector<Buffer> buffers_;
 std::deque<Submission> submissions_;
 std::deque<Pending> pending_;
 std::set<std::pair<UINT64,UINT64>> seenComposition_;
 std::set<UINT64> seenIndependent_;
 UINT current_=UINT_MAX;double offset_=0,uncertainty_=0,lastTarget_=0;

 struct GridRecord1094 {UINT64 id=0;double requestedTick=0;};
 GridRecord1094 gridRecords1094[4096]{};
 double lastDisplay1094=0,scanPeriod1094=1.0/120.0,sourceEpoch1094=0,gridEpoch1094=0;
 bool gridActive1094=false;
 double gridTarget1094(UINT64 id,double source,double desired){
  const char*text=getenv("SMX_PRESENT_GRID_HZ1094");if(!text||lastDisplay1094<=0)return desired;
  double hz=atof(text);if(hz!=60&&hz!=120)throw std::runtime_error("Grid supports own 60/120 output only");
  unsigned divisor=hz==60?2u:1u;double outputPeriod=scanPeriod1094*divisor;
  if(!gridActive1094){
   sourceEpoch1094=source;
   gridEpoch1094=lastDisplay1094+std::floor((source+.034-lastDisplay1094)/scanPeriod1094)*scanPeriod1094;
   gridActive1094=true;
   fprintf(stderr,"DISPLAY_GRID1094 hz=%.3f scan_period_ms=%.6f source_epoch=%.9f grid_epoch=%.9f added_age_ms=%.6f original_timestamps_unchanged=1 no_buffer_extension=1\n",hz,scanPeriod1094*1000,sourceEpoch1094,gridEpoch1094,(gridEpoch1094-source)*1000);
  }
  // Source identity remains untouched. Only the owned API target is locked to physical cadence.
  long long slot=std::llround((source-sourceEpoch1094)*hz);
  double tick=gridEpoch1094+double(slot)*outputPeriod;
  if(!std::isfinite(tick)||tick<=0)throw std::runtime_error("Invalid display grid target");
  gridRecords1094[id%4096]={id,tick};
  return tick-.0005;
 }
 void gridObserve1094(UINT64 id,UINT64 displayed,UINT64 duration){
  if(duration>=80000&&duration<=85000)scanPeriod1094=double(duration)*1e-7;
  double stamp=double(displayed)*1e-7;lastDisplay1094=std::max(lastDisplay1094,stamp);
  auto&record=gridRecords1094[id%4096];
  if(gridActive1094&&record.id==id){
   double residual=stamp-record.requestedTick;
   // Slow work is reported, never hidden by advancing the clock after an entire missed scan.
   if(std::abs(residual)<scanPeriod1094*.45)gridEpoch1094+=std::clamp(residual*.1,-.00005,.00005);
  }
 }
 FILE* log_=nullptr;
 UINT64 submitted_=0,skipped_=0,canceled_=0,compositionInstances_=0,independentUnique_=0,unknown_=0;
 unsigned confirmedGenerated_=0,confirmedOriginal_=0;
 static double now(){LARGE_INTEGER q,f;QueryPerformanceCounter(&q);QueryPerformanceFrequency(&f);return double(q.QuadPart)/f.QuadPart;}
 Submission* lookup(UINT64 id){if(!submissions_.empty()&&id>=submissions_.front().id){auto pos=id-submissions_.front().id;if(pos<submissions_.size()&&submissions_[size_t(pos)].id==id)return &submissions_[size_t(pos)];}for(auto&v:submissions_)if(v.id==id)return &v;return nullptr;}
 void row(const char* event,UINT64 id,UINT64 frame,unsigned detail,UINT64 time,unsigned pc=0,unsigned cc=0,HRESULT hr=S_OK){
  if(!log_)return;auto*s=lookup(id);
  fprintf(log_,"%s,%llu,%d,%.9f,%.9f,%.9f,%.9f,%llu,%u,%llu,%u,%u,0x%08x\n",
   event,(unsigned long long)id,s?int(s->generated):-1,s?s->source:0,s?s->target:0,s?s->submit:0,now(),
   (unsigned long long)frame,detail,(unsigned long long)time,pc,cc,unsigned(hr));
 }
 void timingPending(){
  for(auto i=pending_.begin();i!=pending_.end();){
   COMPOSITION_TARGET_STATS t{};HRESULT hr=DCompositionGetTargetStatistics(i->frame,&i->target,&t);
   if(SUCCEEDED(hr)&&t.presentedStats.presentCount&&t.completedStats.presentCount>=t.presentedStats.presentCount){
    // Preserve raw compositor counts. This is NOT independent per-buffer scanout proof.
    row("composition_timing",i->id,i->frame,t.outstandingPresents,t.completedStats.time,t.presentedStats.presentCount,t.completedStats.presentCount,hr);
    i=pending_.erase(i);
   }else if(now()-i->firstSeen>1.0){
    row("composition_timing_unresolved",i->id,i->frame,t.outstandingPresents,t.completedStats.time,t.presentedStats.presentCount,t.completedStats.presentCount,hr);i=pending_.erase(i);
   }else ++i;
  }
 }
public:
 ScheduledPresenter871(ID3D11Device*d,UINT width,UINT height,UINT count){
  device_.copy_from(d);d->GetImmediateContext(context_.put());
  for(unsigned i=0;i<16;i++){D3D11_QUERY_DESC desc{D3D11_QUERY_EVENT,0};winrt::com_ptr<ID3D11Query> q;winrt::check_hresult(d->CreateQuery(&desc,q.put()));freeQueries876_.push_back(std::move(q));}
  winrt::check_hresult(CreatePresentationFactory(d,__uuidof(IPresentationFactory),factory_.put_void()));
  if(!factory_->IsPresentationSupported())throw std::runtime_error("Composition presentation unsupported");
  winrt::check_hresult(factory_->CreatePresentationManager(manager_.put()));
  winrt::check_hresult(DCompositionCreateSurfaceHandle(COMPOSITIONOBJECT_ALL_ACCESS,nullptr,&surfaceHandle_.value));
  winrt::check_hresult(manager_->CreatePresentationSurface(surfaceHandle_.value,surface_.put()));
  surface_->SetTag(871);
  RECT sourceRect{0,0,LONG(width),LONG(height)};winrt::check_hresult(surface_->SetSourceRect(&sourceRect));
  PresentationTransform identity{1,0,0,1,0,0};winrt::check_hresult(surface_->SetTransform(&identity));
  winrt::check_hresult(surface_->SetLetterboxingMargins(0,0,0,0));
  winrt::check_hresult(surface_->SetAlphaMode(DXGI_ALPHA_MODE_IGNORE));
  winrt::check_hresult(surface_->SetColorSpace(DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709));
  winrt::check_hresult(manager_->GetLostEvent(&lost_.value));
  winrt::check_hresult(manager_->ForceVSyncInterrupt(true));if(const char* hzText1091=getenv("SMX_OWN_PRESENT_HZ1091")){
 double hz1091=atof(hzText1091);if(!std::isfinite(hz1091)||hz1091<60||hz1091>120)throw std::runtime_error("Invalid own preferred presentation rate");
 UINT64 duration1091=UINT64(std::llround(1e7/hz1091));
 HRESULT hr1091=manager_->SetPreferredPresentDuration({duration1091},{2000});
 fprintf(stderr,"OWN_DURATION1091 requested_hz=%.6f duration_100ns=%llu tolerance_100ns=2000 hr=%ld app_only=1 no_ChangeDisplaySettings_or_registry=1 actual_rate_must_be_measured=1\n",hz1091,(unsigned long long)duration1091,long(hr1091));
 winrt::check_hresult(hr1091);
}
  winrt::com_ptr<IDXGIDevice> dx;winrt::check_hresult(d->QueryInterface(__uuidof(IDXGIDevice),dx.put_void()));
  INT prior=0;dx->GetGPUThreadPriority(&prior);INT priority=getenv("SMX_DISPLAY_PRIORITY")?std::clamp(atoi(getenv("SMX_DISPLAY_PRIORITY")),-7,7):3;
  winrt::check_hresult(dx->SetGPUThreadPriority(priority));fprintf(stderr,"DISPLAY872 own_relative_priority=%d previous=%d force_feedback=1 global_settings_changed=0\n",priority,prior);
  winrt::check_hresult(manager_->GetPresentStatisticsAvailableEvent(&statistics_.value));
  for(auto kind:{PresentStatisticsKind_PresentStatus,PresentStatisticsKind_CompositionFrame,PresentStatisticsKind_IndependentFlipFrame})
   winrt::check_hresult(manager_->EnablePresentStatisticsKind(kind,true));
  count=std::clamp(count,3u,5u);
  bool displayable=!(getenv("SMX_PRESENT_DISPLAYABLE")&&strcmp(getenv("SMX_PRESENT_DISPLAYABLE"),"0")==0);
  for(UINT i=0;i<count;i++){
   Buffer b;D3D11_TEXTURE2D_DESC t{};t.Width=width;t.Height=height;t.MipLevels=t.ArraySize=1;t.Format=DXGI_FORMAT_B8G8R8A8_UNORM;t.SampleDesc.Count=1;t.Usage=D3D11_USAGE_DEFAULT;
   t.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
   t.MiscFlags=D3D11_RESOURCE_MISC_SHARED|D3D11_RESOURCE_MISC_SHARED_NTHANDLE;
   if(displayable)t.MiscFlags|=D3D11_RESOURCE_MISC_SHARED_DISPLAYABLE;
   winrt::check_hresult(d->CreateTexture2D(&t,nullptr,b.texture.put()));
   winrt::check_hresult(manager_->AddBufferFromResource(b.texture.get(),b.buffer.put()));
   b.ready=std::make_unique<Handle>();winrt::check_hresult(b.buffer->GetAvailableEvent(&b.ready->value));
   buffers_.push_back(std::move(b));
  }
  hostEnabled1041=getenv("SMX_PRESENT_DIAG1041")&&strcmp(getenv("SMX_PRESENT_DIAG1041"),"1")==0;
  if(hostEnabled1041){HRESULT h1041=manager_->GetPresentRetiringFence(__uuidof(ID3D11Fence),retiring1041.put_void());if(FAILED(h1041)&&h1041!=E_NOINTERFACE&&h1041!=E_NOTIMPL)winrt::check_hresult(h1041);}
  double best=1e9;
  for(int i=0;i<16;i++){double a=now();UINT64 q=0;QueryInterruptTimePrecise(&q);double b=now();if(b-a<best){best=b-a;offset_=q*1e-7-(a+b)*.5;}}
  uncertainty_=best*.5;
  if(uncertainty_>.001)throw std::runtime_error("Presentation clock mapping uncertainty exceeds 1 ms");
  fopen_s(&log_,"app-scheduled-present871.csv","wb");
  if(!log_)throw std::runtime_error("Presentation audit log creation failed");
  setvbuf(log_,nullptr,_IOFBF,65536);
  fprintf(log_,"event,present_id,generated,source_qpc_s,target_qpc_s,submit_qpc_s,observed_qpc_s,composition_frame,detail,raw_time,presented_count,completed_count,hr\n");
  fprintf(stderr,"SCHEDULED871 supported=1 independent_flip_capability=%u buffers=%u displayable=%u width=%u height=%u interrupt_minus_qpc_s=%.9f mapping_uncertainty_us=%.3f model_unchanged=1 target_clock=qpc_default explicit_surface_rect=1\n",
   unsigned(factory_->IsPresentationSupportedWithIndependentFlip()),count,unsigned(displayable),width,height,offset_,uncertainty_*1e6);
 }
 ~ScheduledPresenter871(){
  flushHost1041();
  fprintf(stderr,"SCHEDULED871_SUMMARY submitted=%llu status_skipped=%llu status_canceled=%llu composition_instances=%llu independent_unique=%llu independent_generated=%u independent_original=%u unmatched_events=%llu pending_composition_timing=%zu actual_scanout_acceptance=not_automatic\n",
   (unsigned long long)submitted_,(unsigned long long)skipped_,(unsigned long long)canceled_,(unsigned long long)compositionInstances_,(unsigned long long)independentUnique_,confirmedGenerated_,confirmedOriginal_,(unsigned long long)unknown_,pending_.size());
  fprintf(stderr,"COPY_LIFETIME876 retired=%llu pending=%zu peak=%zu free_queries=%zu source_reuse_only_after_gpu_copy=1\n",(unsigned long long)retired876_,copies_.size(),peakCopies876_,freeQueries876_.size());if(log_)fclose(log_);
 }
 winrt::com_ptr<IUnknown> content(IDCompositionDevice*d){winrt::com_ptr<IUnknown>c;winrt::check_hresult(d->CreateSurfaceFromHandle(surfaceHandle_.value,c.put()));return c;}
 void poll(){
  if(WaitForSingleObject(lost_.value,0)==WAIT_OBJECT_0)throw std::runtime_error("Presentation manager lost");
  for(unsigned n=0;n<2048;n++){
   DWORD available=WaitForSingleObject(statistics_.value,0);if(available==WAIT_TIMEOUT)break;if(available!=WAIT_OBJECT_0)throw std::runtime_error("Presentation statistics event failed");
   winrt::com_ptr<IPresentStatistics>s;winrt::check_hresult(manager_->GetNextPresentStatistics(s.put()));if(!s)break;
   UINT64 id=s->GetPresentId();if(!lookup(id))unknown_++;
   if(s->GetKind()==PresentStatisticsKind_PresentStatus){
    auto st=s.as<IPresentStatusPresentStatistics>();auto status=st->GetPresentStatus();
    skipped_+=status==PresentStatus_Skipped;canceled_+=status==PresentStatus_Canceled;
    row("status",id,st->GetCompositionFrameId(),unsigned(status),0);
   }else if(s->GetKind()==PresentStatisticsKind_IndependentFlipFrame){
    auto st=s.as<IIndependentFlipFramePresentStatistics>();
    const UINT source1041=st->GetOutputVidPnSourceId();const UINT64 displayed1041=st->GetDisplayedTime().value,duration1041=st->GetPresentDuration().value;
    gridObserve1094(id,displayed1041,duration1041);row("independent_display",id,0,source1041,displayed1041);
    row("independent_duration",id,0,source1041,duration1041);row("independent_tag1091",id,0,source1041,UINT64(st->GetContentTag()));
    if(hostEnabled1041)hostRecord1041(3,id,-1,st->GetOutputAdapterLUID(),source1041,displayed1041,duration1041);
    if(seenIndependent_.insert(id).second){independentUnique_++;if(auto*r=lookup(id)){if(r->generated)confirmedGenerated_++;else confirmedOriginal_++;}}
   }else if(s->GetKind()==PresentStatisticsKind_CompositionFrame){
    auto st=s.as<ICompositionFramePresentStatistics>();UINT count=0;const CompositionFrameDisplayInstance* instances=nullptr;
    st->GetDisplayInstanceArray(&count,&instances);UINT64 frame=st->GetCompositionFrameId();
    if(!seenComposition_.insert({id,frame}).second)continue;
    compositionInstances_+=count;
    COMPOSITION_FRAME_STATS fs{};COMPOSITION_TARGET_ID targets[COMPOSITION_STATS_MAX_TARGETS]{};UINT actual=0;
    HRESULT hr=DCompositionGetStatistics(frame,&fs,COMPOSITION_STATS_MAX_TARGETS,targets,&actual);
    row("composition_frame",id,frame,count,fs.targetTime,0,0,hr);
    for(UINT j=0;j<count;j++){
     const auto&v=instances[j];row("composition_instance",id,frame,unsigned(v.instanceKind),0,unsigned(v.requiredCrossAdapterCopy),v.displayVidPnSourceId);
     if(v.instanceKind==CompositionFrameInstanceKind_ComposedToIntermediate||FAILED(hr))continue;
     for(UINT k=0;k<std::min(actual,UINT(COMPOSITION_STATS_MAX_TARGETS));k++){
      auto&t=targets[k];
      if(t.displayAdapterLuid.LowPart!=v.displayAdapterLUID.LowPart||t.displayAdapterLuid.HighPart!=v.displayAdapterLUID.HighPart||t.vidPnSourceId!=v.displayVidPnSourceId||t.uniqueId!=v.displayUniqueId)continue;
      if(pending_.size()>=512){row("timing_overflow",pending_.front().id,pending_.front().frame,0,0);pending_.pop_front();}
      pending_.push_back({id,frame,t,now()});
     }
    }
   }
  }
  timingPending();
  for(auto i=copies_.begin();i!=copies_.end();){BOOL done=FALSE;HRESULT hr=smx1069::call(smx1069::GetDataRetire,(uintptr_t)context_.get(),i->id,0,0,[&]{return context_->GetData(i->query.get(),&done,sizeof(done),D3D11_ASYNC_GETDATA_DONOTFLUSH);});if(FAILED(hr))winrt::check_hresult(hr);if(hr==S_OK&&done){row("copy_complete_observed",i->id,0,0,UINT64((now()-i->submitted)*1e7));freeQueries876_.push_back(std::move(i->query));i=copies_.erase(i);retired876_++;}else ++i;}
  // Session is bounded by the capture controller; retain only a small association window.
  while(submissions_.size()>4096)submissions_.pop_front();
  while(seenComposition_.size()>8192)seenComposition_.erase(seenComposition_.begin());
  while(seenIndependent_.size()>4096)seenIndependent_.erase(seenIndependent_.begin());
 }
 Texture acquire(std::atomic<bool>&stop){
  double begin=now();
  for(;;){
   poll();if(stop&&now()-begin>.2)throw std::runtime_error("Presentation stop drain exceeded 200 ms");
   for(UINT i=0;i<buffers_.size();i++){
    boolean available=false;winrt::check_hresult(smx1069::call(smx1069::IsAvailable,(uintptr_t)buffers_[i].buffer.get(),i,0,0,[&]{return buffers_[i].buffer->IsAvailable(&available);}));
    if(hostEnabled1041)hostRecord1041(1,0,available?1:0,{},0,0,0,S_OK,i);
    if(available){current_=i;winrt::check_hresult(smx1069::call(smx1069::SetBuffer,(uintptr_t)surface_.get(),i,0,0,[&]{return surface_->SetBuffer(buffers_[i].buffer.get());}));return buffers_[i].texture;}
   }
   if(now()-begin>1.0)throw std::runtime_error("Presentation buffers stalled for one second");
   HANDLE events[7]{};UINT n=0;events[n++]=lost_.value;events[n++]=statistics_.value;
   for(auto&b:buffers_)events[n++]=b.ready->value;
   if(smx1069::call(smx1069::AvailabilityWait,0,n,0,0,[&]{return WaitForMultipleObjects(n,events,FALSE,10);})==WAIT_FAILED)throw std::runtime_error("Presentation buffer event wait failed");
  }
 }
 void markCopy(std::shared_ptr<void> lease){
  if(!lease||copyQuery_||copyLease876_)throw std::runtime_error("Invalid copy source lifetime");
  if(freeQueries876_.empty())throw std::runtime_error("Bounded copy query pool exhausted");
  copyQuery_=std::move(freeQueries876_.back());freeQueries876_.pop_back();
  copyLease876_=std::move(lease);context_->End(copyQuery_.get());copySubmit_=now();
 }
 UINT submit(double source,double target,bool generated){
  if(current_==UINT_MAX)throw std::runtime_error("No presentation buffer reserved");
  if(target<=lastTarget_)throw std::runtime_error("Non-increasing presentation target");
  bool useInterrupt=getenv("SMX_PRESENT_CLOCK")&&strcmp(getenv("SMX_PRESENT_CLOCK"),"interrupt")==0;
  const char* advanceText1088=getenv("SMX_IPM_TARGET_ADVANCE1088");double advance1088=advanceText1088?atof(advanceText1088):0;if(!std::isfinite(advance1088)||advance1088<0||advance1088>8)throw std::runtime_error("Invalid own IPM API target advance");double interruptTarget=target-advance1088*.001+(useInterrupt?offset_:0);
  if(!(interruptTarget>0)||!std::isfinite(interruptTarget))throw std::runtime_error("Invalid presentation target");
  UINT64 id=smx1069::call(smx1069::NextId,(uintptr_t)manager_.get(),0,source,target,[&]{return manager_->GetNextPresentId();});
  if(id>UINT_MAX)throw std::runtime_error("Presentation ID overflow");/* Fixed surface tag 871; frame attribution uses GetPresentId. */
  if(!useInterrupt)interruptTarget=gridTarget1094(id,source,interruptTarget);
  winrt::check_hresult(smx1069::call(smx1069::TargetTime,(uintptr_t)manager_.get(),id,source,target,[&]{return manager_->SetTargetTime({UINT64(std::llround(interruptTarget*1e7))});}));
  submissions_.push_back({id,generated,source,target,now()});
  winrt::check_hresult(smx1069::call(smx1069::Present,(uintptr_t)manager_.get(),id,source,target,[&]{return manager_->Present();}));
  {smx1069::Span hostCpu1069(smx1069::HostRecord,0,id,source,target);hostRecord1041(2,id);hostCpu1069.finish(S_OK);}if(copyQuery_){BOOL ready=FALSE;HRESULT hr=smx1069::call(smx1069::GetDataSubmit,(uintptr_t)context_.get(),id,source,target,[&]{return context_->GetData(copyQuery_.get(),&ready,sizeof(ready),D3D11_ASYNC_GETDATA_DONOTFLUSH);});if(FAILED(hr))winrt::check_hresult(hr);row("copy_ready_at_submit",id,0,unsigned(hr==S_OK&&ready),0);copies_.push_back({id,copySubmit_,copyQuery_,std::move(copyLease876_)});peakCopies876_=std::max(peakCopies876_,copies_.size());copyQuery_=nullptr;}submitted_++;lastTarget_=target;current_=UINT_MAX;
  row("submit",id,0,0,UINT64(std::llround(interruptTarget*1e7)));return UINT(id);
 }
 unsigned confirmedGenerated()const{return confirmedGenerated_;}
 unsigned confirmedOriginal()const{return confirmedOriginal_;}
 void drain(unsigned ms){double end=now()+ms*.001;while(now()<end){poll();WaitForSingleObject(statistics_.value,10);}poll();if(log_)fflush(log_);}
};
