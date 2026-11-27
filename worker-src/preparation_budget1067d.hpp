#pragma once
#include <cstdlib>
#include <cmath>
#include <stdexcept>
namespace smx1067d {
inline double gateSeconds(const char*raw){
 if(!raw)return 60.0;
 char*end=nullptr;const double value=std::strtod(raw,&end);
 if(end==raw||!end||*end||!std::isfinite(value)||value<1.0||value>120.0)throw std::runtime_error("R1067D preparation gate wait outside1..120");
 return value;
}
}
