#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef SMX_NPU997_BUILD
#define SMX_NPU997_API __declspec(dllexport)
#else
#define SMX_NPU997_API __declspec(dllimport)
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental subgraph ABI. GPU buffers must stay mapped and alive until destroy.
   Caller must complete GPU producer and HOST_READ visibility before run; after run
   caller must issue HOST_WRITE -> shader-read barrier before GPU consumption.
   No capture/present, no device changes, no silent fallback. One request per handle. */
SMX_NPU997_API void* smx_npu997_create(const char* model_xml,int kind,void* gpu_input,size_t input_bytes,void* gpu_output,size_t output_bytes,int cpu_va,char* error,size_t error_size);
/* kind: 0 encoder NHWC-F16 -> CB8-E4M3; 1 bridge CB8-E4M3 -> CB8-E4M3;
         2 decoder CB8-E4M3 -> pixel-major-F16. All use unchanged conv weights,
         FP16 interiors replacing original E4M3 rounding: quality not accepted. */
typedef struct SmxNpu997Timing{uint32_t abi_version;uint32_t poisoned;double unpack_ms;double npu_ms;double validate_pack_ms;double service_ms;} SmxNpu997Timing;
SMX_NPU997_API int smx_npu997_run(void* handle,SmxNpu997Timing* timing,char* error,size_t error_size);
SMX_NPU997_API void smx_npu997_destroy(void* handle);
#ifdef __cplusplus
}
#endif
