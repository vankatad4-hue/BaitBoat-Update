#pragma once
#include "remote_i2c_owner.h"
#include "radio_watchdog.h"
namespace flytec_rtos {
// Experimental Core 1 coordinator. Core 0 requests polling only.
// All borrowed objects must outlive the worker, even after retirement.
template<class Worker,class Service> class RemoteWorkerRuntime {
public:
 enum class State:uint8_t {Idle,Starting,Running,Retired};
 using Retirement=void(*)(void*);
 // Bind one worker/service pair; neither is owned, so both must outlive retirement.
 RemoteWorkerRuntime(Worker& w,Service& s):worker_(w),service_(s){}
 RemoteWorkerRuntime(const RemoteWorkerRuntime&)=delete;
 RemoteWorkerRuntime& operator=(const RemoteWorkerRuntime&)=delete;
 // Optional application revocation callback, registered before launch.
 // Register exactly one owner-task callback while the runtime is idle.
 bool bindRetirement(Retirement fn,void* context){
  if(!remoteI2cAllowed()||state_!=State::Idle||!fn||retirement_)return false;
  retirement_=fn;context_=context;return true;
 }
 // Start only after physical commissioning and exclusive legacy-owner absence
 // are confirmed; a failed launch is retired and cannot be silently retried.
 bool begin(bool commissioned,bool legacyAbsent){
  if(state_!=State::Idle||!commissioned||!legacyAbsent||!remoteI2cAllowed())return false;
  state_=State::Starting;
  if(!worker_.begin(true)){retire();return false;}
  return true;
 }
 // Supervise worker health and service the owner-side PHY client, retiring on
 // any gate failure before application control can continue through the worker.
 bool tick(uint32_t now){
  if(!remoteI2cAllowed()||(state_!=State::Starting&&state_!=State::Running))return false;
  const auto health=worker_.supervise();
  if(health==RadioWatchdog::State::Fault){retire();return false;}
  // Do not service a queued PHY operation until the pinned worker has produced
  // its first completed-poll heartbeat. This keeps dispatcher ownership dormant
  // through startup and lets the watchdog decide whether the worker is healthy.
  if(health!=RadioWatchdog::State::Healthy)return true;
  state_=State::Running;
  if(!service_.service(now)){retire();return false;}
  return true;
 }
 // Request fail-closed retirement from the bound owner task.
 void requestStop(){if(remoteI2cAllowed()&&state_!=State::Idle)retire();}
 // Report task exit separately from the owner-requested stop transition.
 bool exited()const{return worker_.exited();}
 // Permit worker use only after health supervision reached Running.
 bool permit()const{return state_==State::Running&&worker_.permit();}
 // Read the runtime's owner-side lifecycle state.
 State state()const{return state_;}
private:
 // Revoke application state first, then ask the worker to stop without waiting.
 void retire(){
  if(state_==State::Retired)return;
  state_=State::Retired;
  if(retirement_)retirement_(context_); // revoke application before worker stop
  worker_.requestStop();
 }
 Worker& worker_;Service& service_;
 State state_=State::Idle;
 Retirement retirement_=nullptr;void* context_=nullptr;
};
}
