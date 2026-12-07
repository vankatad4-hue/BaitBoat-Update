#include "dual_phy_worker.h"
#include <cassert>
#include <thread>
#include <chrono>
using namespace flytec_rtos;
struct Fake {
 unsigned calls = 0;
 bool ok = true;
 unsigned label = 0;
 unsigned* order = nullptr;
 unsigned* cursor = nullptr;

 // Record which PHY receives each scheduler turn while retaining its result.
 bool tick(RadioFrameHandoff&, TxGenerationGate&, uint32_t) {
  ++calls;
  if (order && cursor) order[(*cursor)++] = label;
  return ok;
 }
};
static uint32_t clockMs() {
 return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
  std::chrono::steady_clock::now().time_since_epoch()).count());
}

int main() {
 RadioFrameHandoff handoff;
 assert(handoff.begin());
 TxGenerationGate gate;
 assert(gate.transition(1));

 // The first iteration services primary then backup; the next reverses order.
 unsigned order[4] = {};
 unsigned cursor = 0;
 Fake primary{0, true, 1, order, &cursor};
 Fake backup{0, true, 2, order, &cursor};
 DualPhyPoll<Fake, Fake> poll(primary, backup, handoff, gate);
 assert(!poll.status().observed);

 primary.ok = false;
 poll.tick(1);
 assert(primary.calls == 1 && backup.calls == 1);
 assert(cursor == 2 && order[0] == 1 && order[1] == 2);
 auto status = poll.status();
 assert(status.observed && !status.primaryPollOk && status.backupPollOk);

 primary.ok = true;
 backup.ok = false;
 poll.tick(2);
 assert(primary.calls == 2 && backup.calls == 2);
 assert(cursor == 4 && order[2] == 2 && order[3] == 1);
 status = poll.status();
 assert(status.primaryPollOk && !status.backupPollOk);

 // Stop order capture before the worker makes its repeated diagnostic polls.
 primary.order = nullptr;
 backup.order = nullptr;
 DualPhyWorker<decltype(poll)> worker(poll, clockMs);
 assert(!worker.begin(false) && !worker.permit());
 assert(worker.begin(true));
 assert(!worker.begin(true));
 auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
 while (worker.supervise() != RadioWatchdog::State::Healthy) {
  assert(std::chrono::steady_clock::now() < deadline);
  vTaskDelay(1);
 }
 assert(worker.permit());
 worker.stop();
 assert(!worker.permit());
 assert(worker.supervise() == RadioWatchdog::State::Fault);
 assert(!worker.begin(true));
 assert(primary.calls == backup.calls && primary.calls > 2);
 while (activeTasks.load()) vTaskDelay(1);
}
