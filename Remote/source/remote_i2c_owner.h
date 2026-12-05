#pragma once
#include <atomic>
#include <stdint.h>
// Task identity, not merely CPU identity: two tasks on one core can interleave.
namespace flytec_rtos {
class I2cOwnerFence {
public:
 // Bind one nonzero FreeRTOS task identity; later calls may confirm only that
 // same owner and cannot transfer the bus to another task.
 bool bind(uintptr_t token){
  if(!token)return false;
  uintptr_t expected=0;
  return owner_.compare_exchange_strong(expected,token)||expected==token;
 }
 // Permit I2C access only from the task identity previously bound as owner.
 bool allows(uintptr_t token)const{return token!=0&&owner_.load()==token;}
private:
 std::atomic<uintptr_t> owner_{0};
};
}
#ifndef FLYTEC_I2C_OWNER_HOST_ONLY
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
namespace flytec_rtos {
// Return the one process-wide fence shared by Remote I2C users.
inline I2cOwnerFence& remoteI2cOwner(){static I2cOwnerFence owner;return owner;}
// Return the current task's identity, or zero when no task handle exists.
inline uintptr_t remoteI2cTask(){return reinterpret_cast<uintptr_t>(xTaskGetCurrentTaskHandle());}
// Claim Remote I2C ownership for the calling setup/application task.
inline bool bindRemoteI2cOwner(){return remoteI2cOwner().bind(remoteI2cTask());}
// Check the calling task against the single bound owner before every bus access.
inline bool remoteI2cAllowed(){return remoteI2cOwner().allows(remoteI2cTask());}
}
#endif
