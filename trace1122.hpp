#pragma once
#include <windows.h>
#include <atomic>
#include <array>
#include <thread>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <cstdint>
namespace smx {
// One producer per stream. The Vulkan completion path and render loop only enqueue POD data.
struct TraceRow {
 enum Type { source, generated, measure, lost, regain } type;
 uint64_t frame=0,request=0,amount=0,retired=0; double a=0,b=0,c=0;
};
class TraceStream {
 static constexpr unsigned capacity=4096;
 std::array<TraceRow,capacity> rows{};
 std::atomic<uint64_t> written{0},read{0},dropped{0};
 std::atomic<bool> closing{false};
 HANDLE wake=nullptr; FILE* file; bool owns; std::thread writer;
 void output(const TraceRow& v){
  switch(v.type){
   case TraceRow::source:fprintf(file,"%llu,%.9f,%.9f,%llu\n",v.frame,v.a,v.b,v.amount);break;
   case TraceRow::generated:fprintf(file,"{\"event\":\"generated-recorded\",\"frame_id\":%llu,\"request\":%llu,\"generated\":%llu,\"worker_retired_at_output\":%llu,\"host_wait_ms\":%.6f,\"not_scanout_proof\":true}\n",v.frame,v.request,v.amount,v.retired,v.a);break;
   case TraceRow::measure:printf("MEASURE qpc=%.9f t=%.9f duration=%.1f\n",v.a,v.b,v.c);fflush(stdout);break;
   case TraceRow::lost:printf("FOCUS_LOST t=%.6f completed_interval_s=%.6f\n",v.a,v.b);fflush(stdout);break;
   case TraceRow::regain:printf("FOCUS_REGAIN t=%.6f\n",v.a);fflush(stdout);break;
  }
 }
 void drain(){
  for(;;){
   auto n=read.load(std::memory_order_relaxed);auto end=written.load(std::memory_order_acquire);
   for(;n<end;++n)output(rows[n%capacity]);
   read.store(n,std::memory_order_release);if(end)fflush(file);
   if(closing.load(std::memory_order_acquire)&&n==written.load(std::memory_order_acquire))break;
   WaitForSingleObject(wake,250);
  }
 }
public:
 explicit TraceStream(FILE* f,bool owner=false):file(f),owns(owner){
  if(!file)throw std::runtime_error("trace output open failed");
  wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
  if(!wake)throw std::runtime_error("trace wake event failed");
  try{writer=std::thread([this]{drain();});}catch(...){CloseHandle(wake);throw;}
 }
 void push(const TraceRow& v){
  auto n=written.load(std::memory_order_relaxed);if(n-read.load(std::memory_order_acquire)>=capacity){++dropped;return;}
  rows[n%capacity]=v;written.store(n+1,std::memory_order_release);
 }
 ~TraceStream(){
  closing.store(true,std::memory_order_release);SetEvent(wake);writer.join();CloseHandle(wake);
  printf("trace_rows=%llu trace_dropped=%llu\n",(unsigned long long)read.load(),(unsigned long long)dropped.load());
  if(owns)fclose(file);
 }
};
}
