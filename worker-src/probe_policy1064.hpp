#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <stdexcept>
namespace smx1064 {
inline bool enabled(const char*v){if(!v)return false;if(!std::strcmp(v,"0"))return false;if(!std::strcmp(v,"1"))return true;throw std::runtime_error("invalid diagnostic boolean");}
inline bool priority(const char*v){if(!v)return false;if(!std::strcmp(v,"1"))return true;throw std::runtime_error("capture priority accepts absent or 1 only");}
inline void exclusive(bool probe,bool boost){if(probe&&boost)throw std::runtime_error("R1064 diagnostics must change one variable only");}
inline bool fenceReady(uint64_t value,uint64_t wanted){if(value==UINT64_MAX)throw std::runtime_error("private display fence removed");return value>=wanted;}
inline bool canReserve(unsigned used){return used<4096;}
}
