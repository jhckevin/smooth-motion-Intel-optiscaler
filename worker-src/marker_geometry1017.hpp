#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <stdexcept>
namespace marker1017 {
// EXACT existing integer order; changing floor placement would change samples at odd sizes.
struct Geometry {
 uint32_t width=0,height=0,x0=0,span=0;std::array<uint32_t,24>x{};std::array<uint32_t,2>y{};
 Geometry(uint32_t w,uint32_t h):width(w),height(h){
  if(!w||!h||w>16384||h>16384)throw std::runtime_error("Marker source extent invalid");
  for(uint32_t i=0;i<24;++i)x[i]=w/10+(2*i+1)*w/96;
  for(uint32_t r=0;r<2;++r)y[r]=h*4/5+(2*r+1)*h/48;
  x0=x.front();span=x.back()-x0+1;
  if(x.back()>=w||y.back()>=h)throw std::runtime_error("Marker sampling outside texture");
 }
 size_t compactByteOffset(unsigned sample,size_t rowPitch)const{
  if(sample>=48||rowPitch<size_t(span)*4)throw std::runtime_error("Marker compact staging pitch/sample invalid");
  return size_t(sample/24)*rowPitch+size_t(x[sample%24]-x0)*4;
 }
 uint64_t logicalCopyBytes()const{return uint64_t(span)*2*4;}
};
}
