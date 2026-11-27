#pragma once
#include <windows.h>
#include <cstdint>
namespace smx {
inline const char* completionIssue(DWORD wake,LONG status,uint64_t got,uint64_t wanted){
 if(wake==WAIT_TIMEOUT)return "completion_deadline";
 if(wake==WAIT_OBJECT_0+1)return "worker_exit";
 if(wake!=WAIT_OBJECT_0)return "wait_api_failure";
 if(status)return "worker_reported_error";
 if(got!=wanted)return "completion_id_mismatch";
 return nullptr;
}

inline const char* outputIssue(DWORD wake,LONG status,uint64_t accepted,uint64_t fence,uint64_t wanted){
 if(wake==WAIT_TIMEOUT)return "output_deadline";
 if(wake==WAIT_OBJECT_0)return "worker_exit";
 if(wake==WAIT_OBJECT_0+1 || status<0)return "worker_reported_error";
 if(wake!=WAIT_OBJECT_0+2)return "wait_api_failure";
 if(fence==UINT64_MAX)return "device_removed";
 if(accepted!=wanted)return "mailbox_identity_mismatch";
 if(fence!=wanted)return "output_fence_identity_mismatch";
 return nullptr;
}

inline const char* stageName(LONG stage){
 static const char* const names[]={"await_request","queue_input","source_leases","source_copy","infer_submit","infer_finish","output_lease","output_copy","output_fence","publish","output_lease_signal","output_flush"};
 return stage>=0 && static_cast<unsigned>(stage)<sizeof(names)/sizeof(names[0])?names[stage]:"unknown";
}
}
