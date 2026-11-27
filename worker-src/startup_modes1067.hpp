#pragma once
#include "probe_policy1064.hpp"
#include <cstdlib>
namespace smx1067 {
struct StartupModes {bool probe,priority,sourceReturn,oneJob;};
inline StartupModes fromEnvironment(){
 StartupModes s{smx1064::enabled(getenv("SMX_DISPLAY_COPY_PROBE1064")),smx1064::priority(getenv("SMX_CAPTURE_PRIORITY1064")),smx1064::enabled(getenv("SMX_WGC_SOURCE_RETURN1067")),smx1064::enabled(getenv("SMX_ONE_JOB1064"))};
 unsigned count=unsigned(s.probe)+unsigned(s.priority)+unsigned(s.sourceReturn);
 if(count>1)throw std::runtime_error("R1067 startup diagnostics must be tri-exclusive");
 if(s.oneJob&&count!=1)throw std::runtime_error("R1067 one-job requires exactly one explicit diagnostic");
 const char*backend=getenv("SMX_CAPTURE_BACKEND989");
 if(s.sourceReturn&&((backend&&std::strcmp(backend,"wgc"))||smx1064::enabled(getenv("SMX_CAPTURE_TAP1003"))||smx1064::enabled(getenv("SMX_TAP_BORROW1005"))))throw std::runtime_error("R1067 source-return requires actual WGC path without tap/borrow");
 return s;
}
}
