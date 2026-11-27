#pragma once
#include <map>
#include <cstdint>
#include <stdexcept>
// Caller serializes this CPU bookkeeping and its actual GPU Signal with one mutex.
// Only registered/delivered serials are relevant; producer may skip arbitrary source IDs.
// Ready/consumed GPU fences are still required. This class never predicts GPU completion.
class OrderedAck1003 {
 std::map<uint64_t,bool> leases_;
 uint64_t registered_=0,signaled_=0;
public:
 void prime(uint64_t serial){if(!leases_.empty()||registered_||serial==UINT64_MAX)throw std::runtime_error("invalid ack startup prime");registered_=signaled_=serial;}
 void acquire(uint64_t serial){if(!serial||serial==UINT64_MAX||serial<=registered_)throw std::runtime_error("tap delivery serial is not monotonic");leases_.emplace(serial,false);registered_=serial;}
 // No signal for duplicate release or serial that was never registered.
 uint64_t markReleased(uint64_t serial){if(serial<=signaled_)return 0;auto it=leases_.find(serial);if(it==leases_.end())throw std::runtime_error("tap release serial was not leased");it->second=true;uint64_t through=signaled_;for(const auto& item:leases_){if(!item.second)break;through=item.first;}return through>signaled_?through:0;}
 // Invoke ONLY after context4::Signal succeeded; failure must stop the consumer.
 void commitSignal(uint64_t serial){if(serial<=signaled_)throw std::runtime_error("nonmonotonic consumed signal commit");auto found=leases_.find(serial);if(found==leases_.end())throw std::runtime_error("unknown consumed signal commit");for(auto i=leases_.begin();i!=leases_.end()&&i->first<=serial;++i)if(!i->second)throw std::runtime_error("attempted ack across an outstanding older lease");auto end=leases_.upper_bound(serial);leases_.erase(leases_.begin(),end);signaled_=serial;}
 uint64_t signaled() const{return signaled_;}
 size_t outstanding() const{return leases_.size();}
};
