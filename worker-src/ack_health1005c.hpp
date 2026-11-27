#pragma once
// This receipt distinguishes successful CPU-side Signal/ledger commit from
// observed GPU consumption. A null/invalid fence must never report success.
struct FinalAckReceipt1005c {HRESULT releaseFailure=S_OK;uint64_t signaled=0;size_t outstanding=0;uint64_t observed=UINT64_MAX;};
inline bool finalAckHealthy1005c(const FinalAckReceipt1005c&r){return SUCCEEDED(r.releaseFailure)&&r.outstanding==0&&r.observed!=UINT64_MAX;}
