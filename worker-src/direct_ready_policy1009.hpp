#pragma once
#include <cstdint>
#include <stdexcept>
inline uint64_t producerWaitSerial1009(bool reuseFirst,uint64_t first,uint64_t second){if(!second||second==UINT64_MAX||(!reuseFirst&&(!first||first==UINT64_MAX)))throw std::runtime_error("DirectReady1009 missing immutable producer epoch serial");return reuseFirst?second:(first>second?first:second);}
inline bool producerReadyNeverSignal1009(uintptr_t producer,const uintptr_t*signals,unsigned count){if(!producer)return false;for(unsigned i=0;i<count;++i)if(signals[i]==producer)return false;return true;}
