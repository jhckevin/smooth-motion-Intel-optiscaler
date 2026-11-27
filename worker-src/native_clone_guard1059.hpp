#pragma once
#include <cstring>
namespace smx1059 {
inline bool one(const char*v){return v&&std::strcmp(v,"1")==0;}
struct NativeCloneFacts {
 bool pipelinePresent,directInputs,directOutput,auditPresent,liveProofPresent,snapshotPresent;
 bool scheduled,splitDisplay,wgcSession,directTap,borrow,directReady,nativeExtent,twoX,gpuMode;
 const char*cloneValue;const char*optInValue;
};
struct Decision{bool allowed;bool cloneEnabled;const char*reason;};
inline Decision nativeCloneGuard(const NativeCloneFacts&f){
 if(!f.pipelinePresent||!f.directInputs||!f.directOutput||f.auditPresent||f.liveProofPresent||f.snapshotPresent)
  return {false,false,"Native async requires bounded retained input/output; audit/proof/serial snapshot remain forbidden"};
 if(!f.cloneValue&&!f.optInValue)return {true,false,"baseline_native_async"};
 if(!one(f.cloneValue)||!one(f.optInValue))return {false,false,"Native clone requires both exact explicit opt-ins=1; no zero/presence fallback"};
 if(!f.scheduled||!f.splitDisplay||!f.wgcSession||f.directTap||f.borrow||f.directReady||!f.nativeExtent||!f.twoX||!f.gpuMode)
  return {false,false,"Native clone1059 restricted to GPU-only native-size WGC scheduled split-device 2x; no tap/borrow/WSI/normalizer"};
 return {true,true,"native_async_inputs_unchanged_display_clone_D3D_only"};
}
}
