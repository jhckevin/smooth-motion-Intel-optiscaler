#pragma once
#include <stdint.h>
struct SmxProviderStats{
 uint32_t bytes,version;
 uint64_t swapchains_created,fg_contexts_created,configured,prepare_skipped,dispatch_calls,callback_calls;
 uint64_t requests_recorded,generated_frames_recorded,unstarted_skips,unsupported_dispatches;
 uint32_t ready_clients,failed_clients;
};

