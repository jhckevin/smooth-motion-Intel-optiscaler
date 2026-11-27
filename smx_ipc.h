#pragma once
#include <windows.h>
#include <stdint.h>
#define SMX_IPC_MAGIC 0x31584d53u
#define SMX_SLOTS 8u
struct SmxIpc {
 uint32_t magic,version,bytes,width,height,sourceFormat,outputFormat,parentPid;
 LUID adapter;
 uint64_t input[SMX_SLOTS],output[3],inputFence,outputFence,requestEvent,doneEvent,stopEvent,readyEvent;
 volatile LONG ready,busy,status,stopped;
 alignas(8) volatile LONG64 acceptedId,retiredId;
 uint64_t requestId,frameId,firstSerial,secondSerial;
 uint32_t firstSlot,secondSlot,generatedCount; volatile LONG stage;
 double gpuMs,workerMs;
 char error[512];
};
static_assert(sizeof(void*)==8,"Windows x64 only");

