#pragma once
#include <cstdint>
#include <stdexcept>
namespace smx1083 {
struct InputEpoch {uint64_t producer;bool generated;uint64_t ownSignal;};
inline uint64_t producerWait(bool reuseFirst,InputEpoch first,InputEpoch second){
 auto validate=[](InputEpoch e){
  if(e.producer==UINT64_MAX||e.ownSignal==UINT64_MAX)
   throw std::runtime_error("MFG1083 invalid fence sentinel");
  if(e.generated){
   if(e.producer||!e.ownSignal)
    throw std::runtime_error("MFG1083 generated input needs its own signaled native fence");
   return uint64_t(0);
  }
  if(!e.producer)throw std::runtime_error("MFG1083 captured input lacks producer epoch");
  return e.producer;
 };
 auto b=validate(second);auto a=reuseFirst?0:validate(first);
 return a>b?a:b;
}
}

