#include "radio_worker.h"
#include <cassert>
#include <iostream>
#include <thread>
static void poll(void* p){static_cast<std::atomic<unsigned>*>(p)->fetch_add(1);}
struct PollGate { std::atomic<bool> entered{false},release{false}; };
static void blockedPoll(void* p){
 auto& gate=*static_cast<PollGate*>(p);
 gate.entered.store(true,std::memory_order_release);
 while(!gate.release.load(std::memory_order_acquire))vTaskDelay(1);
}
int main(){
 flytec_rtos::RadioWorker w;
 std::atomic<unsigned> count{0};
 assert(!w.begin(nullptr,nullptr));
 failCore=0;assert(!w.begin(poll,&count));assert(!w.running());
 failCore=-1;
 for(int i=0;i<50;++i){
  assert(w.begin(poll,&count));assert(!w.begin(poll,&count));
  auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
  while(w.heartbeat()<3){assert(std::chrono::steady_clock::now()<deadline);vTaskDelay(1);}
  assert(!w.wrongCore());w.stop();w.stop();assert(!w.running());
  auto before=count.load();vTaskDelay(1);assert(count.load()==before);
 }
 while(activeTasks.load())vTaskDelay(1);

 // Owner stop requests must remain nonblocking while a PHY callback is in
 // flight; task join is deferred until the callback has returned.
 PollGate gate;
 assert(w.begin(blockedPoll,&gate));
 auto enteredBy=std::chrono::steady_clock::now()+std::chrono::seconds(3);
 while(!gate.entered.load(std::memory_order_acquire)){
  assert(std::chrono::steady_clock::now()<enteredBy);vTaskDelay(1);
 }
 std::atomic<bool> requestReturned{false};
 std::thread requester([&]{w.requestStop();requestReturned.store(true,std::memory_order_release);});
 auto requestBy=std::chrono::steady_clock::now()+std::chrono::seconds(1);
 while(!requestReturned.load(std::memory_order_acquire)&&std::chrono::steady_clock::now()<requestBy)
  vTaskDelay(1);
 const bool returnedBeforeCallbackRelease=requestReturned.load(std::memory_order_acquire);
 const bool taskStillInCallback=!w.exited();
 gate.release.store(true,std::memory_order_release);
 requester.join();
 auto exitedBy=std::chrono::steady_clock::now()+std::chrono::seconds(3);
 while(!w.exited()){
  assert(std::chrono::steady_clock::now()<exitedBy);vTaskDelay(1);
 }
 assert(returnedBeforeCallbackRelease&&taskStillInCallback);
 while(activeTasks.load())vTaskDelay(1);
 std::cout<<"R30H-95 worker mock PASS\n";
}
