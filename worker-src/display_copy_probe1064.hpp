#pragma once
#include "probe_policy1064.hpp"
#include <array>
#include <condition_variable>
#include <thread>
#include <deque>
class DisplayCopyProbe1064 {
 using Q=Microsoft::WRL::ComPtr<ID3D11Query>;
 struct Slot {Q domain,start,end,release;std::shared_ptr<void> lease;uint64_t token=0;bool busy=false;};
 struct Row {uint64_t token=0,fence=0,present=0,completed=0,gpuStart=0,gpuEnd=0,gpuRelease=0,frequency=0;bool generated=false,ready=false,valid=false;double source=0,target=0,copyCPU=0,releaseCPU=0,signalCPU=0,workerCPU=0,registeredCPU=0,wakeCPU=0,readyCPU=0,readEndCPU=0;HRESULT queryHR=S_FALSE;};
 Microsoft::WRL::ComPtr<ID3D11DeviceContext4> ctx_;Microsoft::WRL::ComPtr<ID3D11Fence> fence_;
 std::array<Slot,16> slots_;std::vector<Row> rows_;std::deque<unsigned> pending_;std::mutex mutex_;std::condition_variable changed_;std::thread worker_;std::atomic<bool> stopping_{false};HANDLE readyEvent_=nullptr,stopEvent_=nullptr;uint64_t nextFence_=0;
 static double now(){LARGE_INTEGER q,f;QueryPerformanceCounter(&q);QueryPerformanceFrequency(&f);return double(q.QuadPart)/f.QuadPart;}
 static void hr(HRESULT v){if(FAILED(v))smxBridgeFailure555("R1064 display probe HRESULT",v);}
 void work(){
  for(;;){unsigned s=0;Row record;
   {std::unique_lock lock(mutex_);changed_.wait(lock,[&]{return stopping_.load()||!pending_.empty();});if(pending_.empty()){if(stopping_)break;continue;}s=pending_.front();record=rows_.at(slots_[s].token-1);}
   record.workerCPU=now();ResetEvent(readyEvent_);hr(fence_->SetEventOnCompletion(record.fence,readyEvent_));record.registeredCPU=now();const double deadline=now()+5.0;
   for(;;){const auto value=fence_->GetCompletedValue();if(value==UINT64_MAX)smxBridgeFailure555("R1064 private display fence removed",ERROR_DEVICE_REMOVED);if(value>=record.fence){record.completed=value;record.readyCPU=now();break;}
    if(now()>deadline)smxBridgeFailure555("R1064 display completion timed out; no retry",WAIT_TIMEOUT);
    HANDLE handles[]={readyEvent_,stopEvent_};DWORD w=WaitForMultipleObjects(stopping_?1:2,handles,FALSE,50);record.wakeCPU=now();if(w==WAIT_FAILED)smxBridgeFailure555("R1064 completion event wait failed",GetLastError());
   }
   D3D11_QUERY_DATA_TIMESTAMP_DISJOINT domain{};auto& slot=slots_[s];HRESULT h0=ctx_->GetData(slot.domain.Get(),&domain,sizeof(domain),D3D11_ASYNC_GETDATA_DONOTFLUSH);HRESULT h1=ctx_->GetData(slot.start.Get(),&record.gpuStart,sizeof(record.gpuStart),D3D11_ASYNC_GETDATA_DONOTFLUSH);HRESULT h2=ctx_->GetData(slot.end.Get(),&record.gpuEnd,sizeof(record.gpuEnd),D3D11_ASYNC_GETDATA_DONOTFLUSH);HRESULT h3=ctx_->GetData(slot.release.Get(),&record.gpuRelease,sizeof(record.gpuRelease),D3D11_ASYNC_GETDATA_DONOTFLUSH);hr(h0);hr(h1);hr(h2);hr(h3);record.queryHR=(h0==S_OK&&h1==S_OK&&h2==S_OK&&h3==S_OK)?S_OK:S_FALSE;record.frequency=domain.Frequency;record.valid=record.queryHR==S_OK&&!domain.Disjoint&&domain.Frequency&&record.gpuEnd>=record.gpuStart&&record.gpuRelease>=record.gpuEnd;record.readEndCPU=now();record.ready=true;
   {std::lock_guard lock(mutex_);auto& row=rows_.at(record.token-1);record.present=row.present;row=record;slot.lease.reset();slot.busy=false;pending_.pop_front();}changed_.notify_all();
  }
 }
public:
 DisplayCopyProbe1064(ID3D11Device*d,ID3D11DeviceContext*c){
  Microsoft::WRL::ComPtr<ID3D11Device5> dev;hr(d->QueryInterface(IID_PPV_ARGS(&dev)));hr(c->QueryInterface(IID_PPV_ARGS(&ctx_)));hr(dev->CreateFence(0,D3D11_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence_)));
  readyEvent_=CreateEventW(nullptr,TRUE,FALSE,nullptr);stopEvent_=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!readyEvent_||!stopEvent_)smxBridgeFailure555("R1064 event create",GetLastError());rows_.reserve(4096);
  for(auto& s:slots_){D3D11_QUERY_DESC q{D3D11_QUERY_TIMESTAMP_DISJOINT,0};hr(d->CreateQuery(&q,&s.domain));q.Query=D3D11_QUERY_TIMESTAMP;hr(d->CreateQuery(&q,&s.start));hr(d->CreateQuery(&q,&s.end));hr(d->CreateQuery(&q,&s.release));}
  worker_=std::thread([this]{work();});smx_log_fprintf989(stderr,"DISPLAY_COPY1064 enabled=1 slots=16 records_max=4096 queries_per_slot=4 private_fence=1 per_frame_disk_write=0 diagnostic_not_performance=1 timestamp_QPC_mapping=unavailable\n");
 }
 uint64_t begin(std::shared_ptr<void>lease,bool generated,double source,double target){
  unsigned s=16;uint64_t token;
  {std::lock_guard lock(mutex_);if(stopping_||!smx1064::canReserve(unsigned(rows_.size())))throw std::runtime_error("R1064 bounded probe record limit/stop");for(unsigned i=0;i<16;i++)if(!slots_[i].busy){s=i;break;}if(s==16)throw std::runtime_error("R1064 bounded query slots exhausted");token=rows_.size()+1;Row row;row.token=token;row.generated=generated;row.source=source;row.target=target;row.copyCPU=now();rows_.push_back(row);slots_[s].token=token;slots_[s].lease=std::move(lease);slots_[s].busy=true;}
  ctx_->Begin(slots_[s].domain.Get());ctx_->End(slots_[s].start.Get());return token;
 }
 unsigned slot(uint64_t token){std::lock_guard guard(mutex_);for(unsigned i=0;i<16;i++)if(slots_[i].busy&&slots_[i].token==token)return i;throw std::runtime_error("R1064 invalid active token");}
 void copied(uint64_t token){unsigned s=slot(token);ctx_->End(slots_[s].end.Get());}
 void released(uint64_t token){unsigned s=slot(token);ctx_->End(slots_[s].release.Get());ctx_->End(slots_[s].domain.Get());const double releaseCPU=now();uint64_t value=++nextFence_;hr(ctx_->Signal(fence_.Get(),value));const double signalCPU=now();{std::lock_guard lock(mutex_);auto& row=rows_.at(token-1);row.fence=value;row.releaseCPU=releaseCPU;row.signalCPU=signalCPU;pending_.push_back(s);}changed_.notify_all();}
 void bind(uint64_t token,uint64_t present){std::lock_guard lock(mutex_);if(!token||token>rows_.size()||rows_[token-1].present)throw std::runtime_error("R1064 duplicate/invalid Present bind");rows_[token-1].present=present;}
 ~DisplayCopyProbe1064(){
  stopping_=true;SetEvent(stopEvent_);changed_.notify_all();if(worker_.joinable())worker_.join();for(auto&s:slots_)if(s.busy)smxBridgeFailure555("R1064 abandoned display copy; retain leases",ERROR_INVALID_STATE);
  FILE*f=smx_log_fopen989("app-display-copy1064.csv","wb");if(!f)smxBridgeFailure555("R1064 receipt file",ERROR_WRITE_FAULT);
  smx_log_fprintf989(f,"token,present_id,generated,source_qpc,target_qpc,copy_begin_cpu_qpc,release_cpu_qpc,signal_cpu_qpc,worker_enter_cpu_qpc,event_registered_cpu_qpc,last_wait_return_cpu_qpc,private_fence_value,completed_value,ready_observed_cpu_qpc,read_end_cpu_qpc,query_hr,query_valid,gpu_start,gpu_end,gpu_release,gpu_frequency,copy_gpu_ms,post_copy_gpu_ms\n");
  for(const auto&r:rows_)smx_log_fprintf989(f,"%llu,%llu,%u,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%llu,%llu,%.9f,%.9f,%ld,%u,%llu,%llu,%llu,%llu,%.9f,%.9f\n",r.token,r.present,unsigned(r.generated),r.source,r.target,r.copyCPU,r.releaseCPU,r.signalCPU,r.workerCPU,r.registeredCPU,r.wakeCPU,r.fence,r.completed,r.readyCPU,r.readEndCPU,long(r.queryHR),unsigned(r.valid),r.gpuStart,r.gpuEnd,r.gpuRelease,r.frequency,r.valid?double(r.gpuEnd-r.gpuStart)*1000/r.frequency:-1.,r.valid?double(r.gpuRelease-r.gpuEnd)*1000/r.frequency:-1.);
  smx_log_fclose989(f);CloseHandle(readyEvent_);CloseHandle(stopEvent_);smx_log_fprintf989(stderr,"DISPLAY_COPY1064 completed=%zu retired_own_leases=1 private_fence_not_shared_with_model=1 GPU_clock_QPC_calibration=unavailable\n",rows_.size());
 }
};
