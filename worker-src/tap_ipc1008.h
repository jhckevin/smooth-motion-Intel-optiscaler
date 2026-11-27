#pragma once
#include <windows.h>
#include <stdint.h>
#include <atomic>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>
// This is a NEW protocol. No aliases, fallback, or v1 named-object access.
#define TAP1008_MAGIC 0x38504154u
#define TAP1008_VERSION 2u
#define TAP1008_SLOTS 3u
#define TAP1008_MAPPING L"Local\\SMXTap1008_MetadataV2"
#define TAP1008_EVENT L"Local\\SMXTap1008_ReadyV2"
#define TAP1008_WINDOW_CLASS L"SMXNativeSource"
enum class TapSourceClockKind1008 : uint32_t {
    Invalid = 0,
    GPUPreCopyCalibrated = 2
};
struct alignas(8) TapSlot1008 {
    volatile LONG sequence;
    uint32_t resourceIndex;
    uint64_t serial;
    uint64_t sourceFrameId;
    int64_t prePresentCpuQpc;
    int64_t hookCopySubmitQpc;
    int64_t sourceClockQpc;
    uint64_t producerResourceHandle;
    uint32_t sourceClockKind;
    uint32_t reservedSlot;
    uint64_t gpuPreCopyTick;
    uint64_t gpuCopyEndTick;
    int64_t readyObservedQpc;
    int64_t publishedQpc;
    uint64_t calibrationGpuTick;
    int64_t calibrationCpuQpc;
    int64_t calibrationBeginQpc;
    int64_t calibrationEndQpc;
    int64_t calibrationDriftQpc;
    int64_t sourceClockUsingInitialCalibrationQpc;
    uint64_t gpuTimestampFrequency;
    uint64_t calibrationOrdinal;
};
struct alignas(8) TapMetadata1008 {
    uint32_t magic, version, structBytes, producerPid;
    uint32_t width, height, dxgiFormat, slotCount;
    uint64_t qpcFrequency;
    uint64_t readyFenceHandle, consumedFenceHandle;
    volatile LONG consumerAttached;
    volatile LONG producerStopped;
    volatile LONG producerInitialized;
    volatile LONG publishedIndex;
    uint32_t consumerPid;
    uint64_t capturedCount, skippedBusyCount;
    uint64_t submittedCount;
    TapSlot1008 slots[TAP1008_SLOTS];
};
static_assert(sizeof(LONG)==4 && sizeof(void*)==8,"R1008 is Windows x86_64 only");
static_assert(std::atomic_ref<uint64_t>::is_always_lock_free,"shared IPC requires lock-free fields");
static_assert(std::is_trivially_copyable_v<TapSlot1008>);
// Exactly one producer writer; consumers never write slot payload. All payload loads/stores
// use lock-free atomic_ref to make same-process threaded CPU stress tests data-race-free.
// Interlocked sequence + full barriers establish stable IPC publication on Windows x64.
template<class T> inline T TapLoad1008(const T& value){return std::atomic_ref<T>(const_cast<T&>(value)).load(std::memory_order_relaxed);}
template<class T> inline void TapStore1008(T& target,T value){std::atomic_ref<T>(target).store(value,std::memory_order_relaxed);}
#define TAP1008_FIELDS(F) \
 F(resourceIndex) F(serial) F(sourceFrameId) F(prePresentCpuQpc) F(hookCopySubmitQpc) \
 F(sourceClockQpc) F(producerResourceHandle) F(sourceClockKind) F(reservedSlot) \
 F(gpuPreCopyTick) F(gpuCopyEndTick) F(readyObservedQpc) F(publishedQpc) \
 F(calibrationGpuTick) F(calibrationCpuQpc) F(calibrationBeginQpc) F(calibrationEndQpc) \
 F(calibrationDriftQpc) F(sourceClockUsingInitialCalibrationQpc) F(gpuTimestampFrequency) F(calibrationOrdinal)
inline void PublishTapSlot1008(TapSlot1008& live,const TapSlot1008& source){
    InterlockedIncrement(&live.sequence); // odd, one writer only
#define SMX1008_STORE(f) TapStore1008(live.f,source.f);
    TAP1008_FIELDS(SMX1008_STORE)
#undef SMX1008_STORE
    MemoryBarrier();
    InterlockedIncrement(&live.sequence); // even, complete snapshot
}
inline bool SnapshotTapSlot1008(TapSlot1008& live,TapSlot1008& out,unsigned retries=8){
    for(unsigned attempt=0;attempt<retries;++attempt){
        LONG before=InterlockedCompareExchange(&live.sequence,0,0);
        if(before&1)continue;
#define SMX1008_LOAD(f) out.f=TapLoad1008(live.f);
        TAP1008_FIELDS(SMX1008_LOAD)
#undef SMX1008_LOAD
        MemoryBarrier();
        if(before==InterlockedCompareExchange(&live.sequence,0,0)){out.sequence=before;return true;}
    }
    return false;
}
#undef TAP1008_FIELDS
inline int64_t MapGpuTick1008(uint64_t tick,uint64_t gpuAnchor,int64_t cpuAnchor,uint64_t gpuFrequency,uint64_t qpcFrequency){
    if(!gpuFrequency||!qpcFrequency||cpuAnchor<0)throw std::runtime_error("invalid clock calibration");
    const long double delta=tick>=gpuAnchor?static_cast<long double>(tick-gpuAnchor):-static_cast<long double>(gpuAnchor-tick);
    const long double scaled=std::round(delta*static_cast<long double>(qpcFrequency)/gpuFrequency);
    if(!std::isfinite(scaled)||scaled>=9223372036854775808.0L||scaled<(-9223372036854775808.0L))throw std::runtime_error("GPU clock mapping overflow");
    const int64_t adjustment=static_cast<int64_t>(scaled);
    if((adjustment>0&&cpuAnchor>INT64_MAX-adjustment)||(adjustment<0&&cpuAnchor<INT64_MIN-adjustment))throw std::runtime_error("QPC clock mapping overflow");
    return cpuAnchor+adjustment;
}
inline bool CanReuseTapSlot1008(uint64_t serial,bool published,uint64_t ready,uint64_t consumed){
    if(ready==UINT64_MAX||consumed==UINT64_MAX)throw std::runtime_error("invalid shared fence; failstop");
    return !serial||(published&&ready>=serial&&consumed>=serial);
}
inline bool ValidPublishedTapSlot1008(const TapSlot1008&s,uint64_t ready){
    return ready!=UINT64_MAX&&s.serial&&s.serial!=UINT64_MAX&&s.serial<=ready&&s.resourceIndex<TAP1008_SLOTS&&
      s.sourceClockKind==uint32_t(TapSourceClockKind1008::GPUPreCopyCalibrated)&&
      s.gpuPreCopyTick&&s.gpuCopyEndTick>=s.gpuPreCopyTick&&s.gpuTimestampFrequency&&
      s.sourceClockQpc>0&&s.readyObservedQpc>0&&s.publishedQpc>=s.readyObservedQpc&&
      s.calibrationEndQpc>=s.calibrationBeginQpc&&s.calibrationOrdinal;
}
// GPU-ready publication is independent of the next game Present. sourceClockQpc is the
// timestamp BEFORE capture-copy work on the game's DIRECT queue, AFTER prior same-queue
// rendering work. This is not game simulation start, not a CPU pre-Present timestamp, and
// not a guarantee that all unrelated compute queues have completed without game waits.
// 3 bounded shared textures; no reuse before BOTH ready AND ordered consumed complete.
// Consumer may borrow, but ACK only after all reads are complete/ordered on its GPU queue.
