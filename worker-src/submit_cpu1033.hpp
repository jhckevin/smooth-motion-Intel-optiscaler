#pragma once
#include <windows.h>
#include <atomic>
#include <array>
#include <cstdlib>
#include <cstring>
struct SubmitCpuRecord1033 {
 uint64_t sequence=0,job=0,fence=0,cycleBegin=0,cycleEnd=0,userBegin=0,userEnd=0,kernelBegin=0,kernelEnd=0;int64_t qpcBegin=0,qpcEnd=0;
 DWORD tid=0,beginGroup=0,beginCPU=0,endGroup=0,endCPU=0;unsigned api=0,count=0,wait0=0,signal0=0,wait1=0,signal1=0;BOOL timesBegin=FALSE,timesEnd=FALSE,cyclesBegin=FALSE,cyclesEnd=FALSE;int priority=THREAD_PRIORITY_ERROR_RETURN;
 DWORD qosAvailable=0,qosControl=0,qosState=0,threadAffinityAvailable=0,threadGroup=0;uint64_t threadAffinity=0;
};
struct SubmitCpuRuntime1033 {
 std::array<SubmitCpuRecord1033,4096>records{};std::array<std::atomic<bool>,4096>ready{};std::atomic<uint64_t>next{0},truncated{0};bool enabled=false;
 SubmitCpuRuntime1033(){const char*v=getenv("SMX_SUBMIT_CPU_AUDIT1033");enabled=v&&strcmp(v,"1")==0;}
};
inline SubmitCpuRuntime1033&submitCpuRuntime1033(){static SubmitCpuRuntime1033 r;return r;}
inline uint64_t filetime1033(const FILETIME&t){return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;}

class SubmitCpuScope1033 {
 SubmitCpuRuntime1033&r;SubmitCpuRecord1033*p=nullptr;size_t index=0;DWORD originalError=0;
 static void sample(SubmitCpuRecord1033&p,bool end){
  HANDLE t=GetCurrentThread();FILETIME created{},exit{},kernel{},user{};BOOL times=GetThreadTimes(t,&created,&exit,&kernel,&user);ULONG64 cycles=0;BOOL gotCycles=QueryThreadCycleTime(t,&cycles);PROCESSOR_NUMBER cpu{};GetCurrentProcessorNumberEx(&cpu);
  if(end){p.timesEnd=times;p.cyclesEnd=gotCycles;p.userEnd=filetime1033(user);p.kernelEnd=filetime1033(kernel);p.cycleEnd=cycles;p.endGroup=cpu.Group;p.endCPU=cpu.Number;}
  else{p.timesBegin=times;p.cyclesBegin=gotCycles;p.userBegin=filetime1033(user);p.kernelBegin=filetime1033(kernel);p.cycleBegin=cycles;p.beginGroup=cpu.Group;p.beginCPU=cpu.Number;}
 }
public:
 SubmitCpuScope1033(unsigned api,uint64_t job,uint64_t fence,unsigned count=0,unsigned w0=0,unsigned s0=0,unsigned w1=0,unsigned s1=0,bool force=false):r(submitCpuRuntime1033()){

  if(!force&&!r.enabled)return;originalError=GetLastError();uint64_t n=r.next.fetch_add(1);if(n>=r.records.size()){++r.truncated;return;}index=size_t(n);p=&r.records[index];p->sequence=n+1;p->api=api;p->job=job;p->fence=fence;p->count=count;p->wait0=w0;p->signal0=s0;p->wait1=w1;p->signal1=s1;p->tid=GetCurrentThreadId();sample(*p,false);LARGE_INTEGER q{};QueryPerformanceCounter(&q);p->qpcBegin=q.QuadPart;SetLastError(originalError);
 }
 void end()noexcept{
  if(!p)return;DWORD saved=GetLastError();LARGE_INTEGER q{};QueryPerformanceCounter(&q);p->qpcEnd=q.QuadPart;sample(*p,true);
  // Read ONLY this calling thread's state; no priority/QoS/affinity changes.
  p->priority=GetThreadPriority(GetCurrentThread());GROUP_AFFINITY affinity{};p->threadAffinityAvailable=GetThreadGroupAffinity(GetCurrentThread(),&affinity);p->threadGroup=affinity.Group;p->threadAffinity=uint64_t(affinity.Mask);

  THREAD_POWER_THROTTLING_STATE qos{};qos.Version=THREAD_POWER_THROTTLING_CURRENT_VERSION;p->qosAvailable=GetThreadInformation(GetCurrentThread(),ThreadPowerThrottling,&qos,sizeof(qos));p->qosControl=qos.ControlMask;p->qosState=qos.StateMask;
  r.ready[index].store(true,std::memory_order_release);p=nullptr;SetLastError(saved);
 }
 ~SubmitCpuScope1033(){end();}
};
inline void flushSubmitCpu1033(){
 auto&r=submitCpuRuntime1033();if(r.next==0)return;LARGE_INTEGER f{};QueryPerformanceFrequency(&f);
 if(FILE*out=smx_log_fopen989("app-submit-cpu1033.csv","wb")){
  smx_log_fprintf989(out,"sequence,api,job,fence,tid,qpc_frequency,qpc_begin,qpc_end,user_begin_100ns,user_end_100ns,kernel_begin_100ns,kernel_end_100ns,cycles_begin,cycles_end,times_begin_ok,times_end_ok,cycles_begin_ok,cycles_end_ok,begin_group,begin_cpu,end_group,end_cpu,priority,qos_available,qos_control,qos_state,affinity_available,thread_group,thread_affinity,submit_count,wait0,signal0,wait1,signal1\n");
  for(size_t i=0;i<r.records.size();++i){if(!r.ready[i].load(std::memory_order_acquire))continue;auto&p=r.records[i];

   smx_log_fprintf989(out,"%llu,%u,%llu,%llu,%lu,%lld,%lld,%lld,%llu,%llu,%llu,%llu,%llu,%llu,%d,%d,%d,%d,%lu,%lu,%lu,%lu,%d,%lu,%lu,%lu,%lu,%lu,%llu,%u,%u,%u,%u,%u\n",(unsigned long long)p.sequence,p.api,(unsigned long long)p.job,(unsigned long long)p.fence,p.tid,(long long)f.QuadPart,(long long)p.qpcBegin,(long long)p.qpcEnd,(unsigned long long)p.userBegin,(unsigned long long)p.userEnd,(unsigned long long)p.kernelBegin,(unsigned long long)p.kernelEnd,(unsigned long long)p.cycleBegin,(unsigned long long)p.cycleEnd,int(p.timesBegin),int(p.timesEnd),int(p.cyclesBegin),int(p.cyclesEnd),p.beginGroup,p.beginCPU,p.endGroup,p.endCPU,p.priority,p.qosAvailable,p.qosControl,p.qosState,p.threadAffinityAvailable,p.threadGroup,(unsigned long long)p.threadAffinity,p.count,p.wait0,p.signal0,p.wait1,p.signal1);
  }smx_log_fclose989(out);
 }

 if(FILE*out=smx_log_fopen989("app-submit-cpu1033-summary.json","wb")){smx_log_fprintf989(out,"{\"capacity\":4096,\"attempted\":%llu,\"truncated\":%llu,\"hardware_performance_acceptance\":false,\"process_state_changed\":false,\"cpu_time_precision_unknown\":true,\"clock_sampling_outside_api_wall\":true}\n",(unsigned long long)r.next.load(),(unsigned long long)r.truncated.load());smx_log_fclose989(out);}
}


