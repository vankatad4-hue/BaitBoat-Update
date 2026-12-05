#pragma once
// R30H-95: dormant single-owner radio polling worker.
// Callback must be bounded, nonblocking, and must not access actuators or LVGL.
// Lifecycle calls require one exclusive owner outside the worker.
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <atomic>
#include <stdint.h>
namespace flytec_rtos {
class RadioWorker {
public:
 using Poll = void (*)(void*);
 // Start idle; no task exists until begin() passes its authorization checks.
 RadioWorker() = default;
 RadioWorker(const RadioWorker&) = delete;
 RadioWorker& operator=(const RadioWorker&) = delete;
 // Create the pinned polling task once; reject invalid callbacks, duplicate
 // launches and single-core targets where the configured worker core is absent.
 bool begin(Poll poll, void* context) {
  if (!poll || running_.load() || !done_.load()) return false;
#if defined(CONFIG_FREERTOS_UNICORE) && CONFIG_FREERTOS_UNICORE
  (void)context;
  return false;
#else
  poll_=poll; context_=context;
  heartbeat_.store(0); wrongCore_.store(false);
  done_.store(false); running_.store(true);
  if (xTaskCreatePinnedToCore(&entry,"flytec_radio",4096,this,
       tskIDLE_PRIORITY+1,nullptr,0)!=pdPASS) {
   running_.store(false); done_.store(true); return false;
  }
  return true;
#endif
 }
 // Nonblocking owner request; completed callbacks and task retirement
 // must be observed separately. Never equate exit with RF quiescence.
 // Clear the run request without joining or claiming hardware has gone quiet.
 void requestStop(){running_.store(false);}
 // Report task completion so borrowed storage can be retained until safe cleanup.
 bool exited()const{return done_.load();}
 // Owner-side blocking join for non-emergency teardown after callbacks are bounded.
 void stop() {
  requestStop();
  while (!exited()) vTaskDelay(1);
 }
 // Join the task before this object and its callback context are destroyed.
 ~RadioWorker(){stop();}
 // Return completed poll callbacks, which the watchdog uses as progress evidence.
 uint32_t heartbeat() const {return heartbeat_.load();}
 // Expose an affinity violation detected by the task itself.
 bool wrongCore() const {return wrongCore_.load();}
 // Report the requested run state; use exited() for actual task completion.
 bool running() const {return running_.load();}
private:
 // FreeRTOS entry point forwarding to the instance-owned run loop.
 static void entry(void* p){static_cast<RadioWorker*>(p)->run();}
 // Execute bounded polls only on core zero and publish completion before exit.
 void run(){
  while(running_.load()){
   if(xPortGetCoreID()!=0){wrongCore_.store(true);running_.store(false);break;}
   poll_(context_);
   heartbeat_.fetch_add(1);
   vTaskDelay(1);
  }
  done_.store(true);
  vTaskDelete(nullptr);
 }
 Poll poll_=nullptr;
 void* context_=nullptr;
 std::atomic<bool> running_{false},done_{true},wrongCore_{false};
 std::atomic<uint32_t> heartbeat_{0};
};
}
