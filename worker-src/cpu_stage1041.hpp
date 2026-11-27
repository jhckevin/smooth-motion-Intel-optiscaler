#pragma once
#include <optional>
#include "submit_cpu1033.hpp"
inline bool stageCPUEnabled1041(uint64_t job){static const bool on=[](){const char*v=getenv("SMX_CPU_STAGES1041");return v&&strcmp(v,"1")==0;}();return on&&job>0&&job<=8;}
class StageCPU1041 {
 std::optional<SubmitCpuScope1033> scope;
public:
 StageCPU1041(unsigned stage,uint64_t job,uint64_t fence){if(stageCPUEnabled1041(job))scope.emplace(stage,job,fence,0,0,0,0,0,true);}
};
