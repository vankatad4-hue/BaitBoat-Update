#define FLYTEC_I2C_OWNER_HOST_ONLY
#include "remote_i2c_owner.h"
#include <atomic>
#include <cassert>
#include <thread>
int main(){
 flytec_rtos::I2cOwnerFence fence;
 assert(!fence.allows(1)&&!fence.bind(0));
 assert(fence.bind(1)&&fence.bind(1)&&fence.allows(1));
 std::thread other([&]{assert(!fence.bind(2)&&!fence.allows(2));});
 other.join();
 assert(fence.allows(1)&&!fence.allows(0));

 // Race the first claim: one task identity may win, but the loser cannot
 // bind afterward or gain access to the already-owned I2C bus.
 flytec_rtos::I2cOwnerFence contested;
 std::atomic<unsigned> ready{0};
 std::atomic<bool> start{false};
 bool firstClaim = false;
 bool secondClaim = false;
 auto claim = [&](uintptr_t token, bool& result) {
  ready.fetch_add(1, std::memory_order_release);
  while (!start.load(std::memory_order_acquire)) std::this_thread::yield();
  result = contested.bind(token);
 };
 std::thread first([&] { claim(11, firstClaim); });
 std::thread second([&] { claim(22, secondClaim); });
 while (ready.load(std::memory_order_acquire) != 2) std::this_thread::yield();
 start.store(true, std::memory_order_release);
 first.join();
 second.join();
 assert(firstClaim != secondClaim);
 assert(contested.allows(firstClaim ? 11 : 22));
 assert(!contested.allows(firstClaim ? 22 : 11));
}
