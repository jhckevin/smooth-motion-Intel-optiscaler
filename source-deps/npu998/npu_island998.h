#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef SMX_NPU998_BUILD
#define SMX998 __declspec(dllexport)
#else
#define SMX998 __declspec(dllimport)
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef struct SmxBuffer998 {void* data;size_t bytes;} SmxBuffer998;
typedef struct SmxTime998 {
 uint32_t abi_version,poisoned;
 int64_t qpc_frequency,qpc_enter,qpc_submit,qpc_complete,qpc_validated,qpc_return;
 double npu_ms,validate_copy_ms,total_ms;
} SmxTime998;
/* All ports F16/static, <=16 in/out, <=64 MiB total. Caller fences producer
   and keeps mappings alive. Outputs valid only after successful run + consumer
   visibility barrier. One request per handle. NPU-only, no automatic fallback.
   cpu_va=1 imports aligned input pointers, host-binds other inputs and logs this. */
SMX998 void* smx_npu998_create(const char* xml,const SmxBuffer998* in,size_t ni,const SmxBuffer998* out,size_t no,int cpu_va,char* error,size_t error_n);
SMX998 int smx_npu998_run(void* handle,SmxTime998* timing,char* error,size_t error_n);
SMX998 void smx_npu998_destroy(void* handle);
#ifdef __cplusplus
}
#endif
