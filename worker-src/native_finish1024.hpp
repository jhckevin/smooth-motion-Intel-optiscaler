#pragma once
// Called only after successful suffix submit. Input publication already happened
// before its CPU lock was released. Never touch unlocked input counters here.
template<class Image,class Counter>
inline void publishNativeSuffix1024(bool npu,unsigned first,Image*const*items,const Counter*signals){unsigned begin=npu?2:first;for(unsigned k=begin;k<3;k++)items[k]->sync948->value=signals[k];}
