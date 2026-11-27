#pragma once
#include <windows.h>
#include <array>
#include <atomic>
#include <mutex>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <exception>
#include <winrt/base.h>
namespace smx1069 {
enum Tag:unsigned {NextId=1,TargetTime,Present,SetBuffer,IsAvailable,AvailabilityWait,GetDataSubmit,GetDataRetire,HostRecord,SourceClose,SourceLock,SourceMonitorWait,RetiringValue};
struct Sample {int64_t qpc=0;uint64_t user=0,kernel=0,cycles=0;DWORD tid=0,cpu=0;unsigned valid=0;};
inline uint64_t filetime(FILETIME v)noexcept{return uint64_t(v.dwHighDateTime)<<32|v.dwLowDateTime;}
inline Sample sample(bool end=false)noexcept {Sample s;LARGE_INTEGER early{};if(end&&QueryPerformanceCounter(&early)){s.qpc=early.QuadPart;s.valid|=4;}FILETIME c{},e{},k{},u{};s.tid=GetCurrentThreadId();s.cpu=GetCurrentProcessorNumber();if(GetThreadTimes(GetCurrentThread(),&c,&e,&k,&u)){s.user=filetime(u);s.kernel=filetime(k);s.valid|=1;}ULONG64 cycles=0;if(QueryThreadCycleTime(GetCurrentThread(),&cycles)){s.cycles=cycles;s.valid|=2;}LARGE_INTEGER q{};if(!end&&QueryPerformanceCounter(&q)){s.qpc=q.QuadPart;s.valid|=4;}return s;}
struct Row {uint64_t sequence=0,object=0,id=0;double source=0,due=0;unsigned tag=0;int64_t result=0;Sample begin{},end{};};
class Trace {
 std::array<Row,16384> rows_{};std::mutex mutex_;uint64_t attempts_=0;size_t used_=0;bool enabled_=false,flushed_=false;struct ClockRow{const char*phase;int64_t begin,end,freq;uint64_t interrupt,unbiased;};std::array<ClockRow,2>clockRows_{};size_t clocks_=0;
public:
 Trace()noexcept{enabled_=getenv("SMX_IPM_CPU_TRACE1069")&&strcmp(getenv("SMX_IPM_CPU_TRACE1069"),"1")==0;}
 bool enabled()const noexcept{return enabled_;}
 void append(Row row)noexcept{if(!enabled_)return;DWORD last=GetLastError();int saved=errno;try{std::lock_guard lock(mutex_);row.sequence=++attempts_;if(used_<rows_.size())rows_[used_++]=row;}catch(...){ }errno=saved;SetLastError(last);}
 void clock(const char*phase)noexcept{if(!enabled_||clocks_>=clockRows_.size())return;DWORD last=GetLastError();int saved=errno;LARGE_INTEGER b{},e{},freq{};ULONGLONG interrupt=0,unbiased=0;QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&b);QueryInterruptTimePrecise(&interrupt);QueryUnbiasedInterruptTimePrecise(&unbiased);QueryPerformanceCounter(&e);clockRows_[clocks_++]={phase,b.QuadPart,e.QuadPart,freq.QuadPart,interrupt,unbiased};errno=saved;SetLastError(last);}
 void flush()noexcept{if(!enabled_||flushed_)return;flushed_=true;clock("end");std::lock_guard lock(mutex_);FILE*f=std::fopen("app-ipm-cpu1069.csv","wb");if(f){std::fprintf(f,"sequence,tag,object,present_or_fence_id,source_qpc,due_qpc,qpc_begin,qpc_end,tid_begin,tid_end,cpu_begin,cpu_end,user_begin_100ns,user_end_100ns,kernel_begin_100ns,kernel_end_100ns,cycles_begin,cycles_end,valid_begin,valid_end,result\n");for(size_t i=0;i<used_;++i){auto&r=rows_[i];std::fprintf(f,"%llu,%u,%llu,%llu,%.9f,%.9f,%lld,%lld,%lu,%lu,%lu,%lu,%llu,%llu,%llu,%llu,%llu,%llu,%u,%u,%lld\n",(unsigned long long)r.sequence,r.tag,(unsigned long long)r.object,(unsigned long long)r.id,r.source,r.due,(long long)r.begin.qpc,(long long)r.end.qpc,r.begin.tid,r.end.tid,r.begin.cpu,r.end.cpu,(unsigned long long)r.begin.user,(unsigned long long)r.end.user,(unsigned long long)r.begin.kernel,(unsigned long long)r.end.kernel,(unsigned long long)r.begin.cycles,(unsigned long long)r.end.cycles,r.begin.valid,r.end.valid,(long long)r.result);}std::fclose(f);}FILE*m=std::fopen("app-ipm-cpu1069.json","wb");if(m){std::fprintf(m,"{\"schema\":\"SMX_CPU_SEGMENTS1069_V1\",\"capacity\":16384,\"attempts\":%llu,\"written\":%zu,\"truncated\":%llu,\"gpu_queries_added\":0,\"clock_correction\":false,\"threadtimes_coarse\":true,\"cycles_are_not_time\":true}\n",(unsigned long long)attempts_,used_,(unsigned long long)(attempts_-used_));std::fclose(m);}FILE*c=std::fopen("app-clock-domains1069.csv","wb");if(c){std::fprintf(c,"phase,qpc_begin,qpc_end,qpc_frequency,interrupt_100ns,unbiased_interrupt_100ns,no_time_correction\n");for(size_t i=0;i<clocks_;++i){auto&r=clockRows_[i];std::fprintf(c,"%s,%lld,%lld,%lld,%llu,%llu,1\n",r.phase,(long long)r.begin,(long long)r.end,(long long)r.freq,(unsigned long long)r.interrupt,(unsigned long long)r.unbiased);}std::fclose(c);}}
};
inline Trace&trace(){static Trace t;return t;}
class Span {Row row_{};bool enabled_,finished_=false;public:Span(unsigned tag,uint64_t object=0,uint64_t id=0,double source=0,double due=0)noexcept:enabled_(trace().enabled()){if(enabled_){DWORD last=GetLastError();int saved=errno;row_.tag=tag;row_.object=object;row_.id=id;row_.source=source;row_.due=due;row_.begin=sample();errno=saved;SetLastError(last);}}void finish(int64_t result=0)noexcept{if(enabled_&&!finished_){finished_=true;DWORD last=GetLastError();int saved=errno;row_.end=sample(true);row_.result=result;trace().append(row_);errno=saved;SetLastError(last);}}~Span(){finish(INT64_MIN);}};
struct Lifetime {Lifetime(){trace().clock("startup");}~Lifetime(){trace().flush();}};
template<class F>auto call(unsigned tag,uint64_t object,uint64_t id,double source,double due,F&&f){Span span(tag,object,id,source,due);auto result=f();span.finish(int64_t(result));return result;}
enum class CloseError {HResult=1,StdException=2,Unknown=3};
template<class Close,class Fatal>void closeChecked(Close&&close,Fatal&&fatal){try{close();}catch(const winrt::hresult_error&e){fatal(CloseError::HResult,int64_t(e.code().value));std::abort();}catch(const std::exception&){fatal(CloseError::StdException,E_FAIL);std::abort();}catch(...){fatal(CloseError::Unknown,E_UNEXPECTED);std::abort();}}
}
