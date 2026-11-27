#pragma once
#include <array>
#include <cstdint>
struct PresentBinding1041 {uint64_t id=0;unsigned index=0;uintptr_t buffer=0,texture=0;};
class PresentBindings1041 {
 std::array<PresentBinding1041,4096> records{};
public:
 void bind(uint64_t id,unsigned index,uintptr_t buffer,uintptr_t texture){if(id)records[id%records.size()]={id,index,buffer,texture};}
 const PresentBinding1041*find(uint64_t id)const{if(!id)return nullptr;const auto&r=records[id%records.size()];return r.id==id?&r:nullptr;}
};
