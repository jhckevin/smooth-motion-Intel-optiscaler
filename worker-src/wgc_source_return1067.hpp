#pragma once
#include <cstdint>
#include <limits>
#include <stdexcept>
// Caller serializes the shared frame owner. No event reset, polling, or GPU operation.
struct SourceReturn1067 {
 bool enabled=false,wgc=false,descCached=false,returned=false;
 uint64_t readyValue=0;unsigned closeCount=0;
 bool canReturn(uint64_t required,uint64_t completed)const {
  if(!enabled||!wgc||returned)return false;
  if(!descCached||!required||completed==std::numeric_limits<uint64_t>::max()||completed<required)
   throw std::runtime_error("R1067 refuses source return without completed capture fence/description");
  return true;
 }
 void commit(uint64_t required){if(returned)throw std::runtime_error("R1067 duplicate source close commit");returned=true;readyValue=required;++closeCount;}
};
