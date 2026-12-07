#include "remote_async_tx.h"
#include "bounded_tx_service.h"
#include <cassert>
#include <chrono>
#include <thread>
using namespace flytec_rtos;
using A=RemoteAsyncTx;
struct Driver {
 unsigned starts=0;TxRequest last{};bool ready=true;
 static bool start(void* p,const TxRequest& r){
  auto& d=*static_cast<Driver*>(p);if(!d.ready)return false;
  ++d.starts;d.last=r;return true;
 }
};
struct BlockingDriver {
 std::atomic<bool> entered{false},release{false};
 static bool start(void* p){
  auto& d=*static_cast<BlockingDriver*>(p);
  d.entered.store(true,std::memory_order_release);
  while(!d.release.load(std::memory_order_acquire))std::this_thread::yield();
  return true;
 }
 static bool accept(void*){return true;}
};
static RadioFrame frame(PhyLink l,uint16_t id,bool stop){
 RadioFrame f{};f.type=RADIO_MSG_ACTION;f.sessionEpoch=1;f.commandId=id;
 f.flags=l==PhyLink::Backup?RADIO_FLAG_BACKUP_LINK:0;
 f.payload[0]=stop?CMD_EMERGENCY_STOP:CMD_SET_MODE;return f;
}
int main(){
 assert(bindRemoteI2cOwner());RemoteRadioOwner owner;assert(owner.claimWorker(true));
 RadioFrameHandoff h;assert(h.begin());TxGenerationGate gate;
 A tx(owner,h,gate);BoundedTxService service;Driver d;A::Result out;uint32_t t=0,old=0;
 constexpr auto p=PhyLink::Primary,b=PhyLink::Backup;
 assert(tx.beginSession(1));assert(tx.submit(p,frame(p,1,false),0,100,0,t)==A::Submit::Denied);
 assert(tx.rearm(true));
 assert(tx.submit(p,frame(p,1,false),0,100,0,old)==A::Submit::Queued);
 d.ready=false;assert(service.tick(h,p,gate,&Driver::start,&d,1));assert(d.starts==0);
 assert(tx.requestStop(9));assert(tx.submit(p,frame(p,8,true),2,100,2,t)==A::Submit::Denied);
 assert(tx.submit(p,frame(p,9,true),2,100,2,t)==A::Submit::Queued);
 const auto stopTicket=t;assert(tx.submit(b,frame(b,9,true),2,100,2,t)==A::Submit::Queued);
 d.ready=true;assert(service.tick(h,p,gate,&Driver::start,&d,3));assert(d.last.ticket==stopTicket);
 assert(h.offerCompletion(p,TxCompletion{old,d.last.generation,p,true,TxEvidence::NrfAck}));
 assert(h.offerCompletion(p,TxCompletion{stopTicket,d.last.generation,b,true,TxEvidence::NrfAck}));
 assert(!tx.take(p,3,out));
 assert(h.offerCompletion(p,TxCompletion{stopTicket,d.last.generation,p,true,TxEvidence::NrfAck}));
 assert(tx.take(p,4,out)&&out.stop&&out.commandId==9&&out.outcome==A::Outcome::NrfAck);
 assert(out.kind==A::Kind::Stop&&out.messageType==RADIO_MSG_ACTION&&out.epoch==1&&out.createdMs==2&&out.lifetimeMs==100);
 assert(gate.stopped()&&!tx.take(p,4,out));
 // The pre-STOP motion may still be physically present in the ordinary
 // mailbox, but its generation is stale and must never reach the PHY.
 const auto startsAfterStop=d.starts;
 assert(service.tick(h,p,gate,&Driver::start,&d,4));
 assert(d.starts==startsAfterStop);
 assert(tx.submit(p,frame(p,10,false),4,100,4,t)==A::Submit::Denied);
 assert(service.tick(h,b,gate,&Driver::start,&d,4));
 assert(h.offerCompletion(b,TxCompletion{d.last.ticket,d.last.generation,b,false,TxEvidence::LocalReady}));
 assert(tx.take(b,5,out)&&out.stop&&out.commandId==9&&out.outcome==A::Outcome::LocalReady);
 // Original deadline survives dequeue and busy retry, including wrap.
 assert(tx.rearm(true));const auto start=UINT32_MAX-4;
 assert(tx.submit(p,frame(p,2,false),start,10,start,t)==A::Submit::Queued);
 const auto before=d.starts;d.ready=false;
 assert(service.tick(h,p,gate,&Driver::start,&d,1));
 d.ready=true;assert(service.tick(h,p,gate,&Driver::start,&d,5));
 assert(d.starts==before&&tx.take(p,5,out)&&out.outcome==A::Outcome::Expired);
 assert(out.kind==A::Kind::Ordinary&&out.commandId==2&&out.createdMs==start&&out.lifetimeMs==10);
 assert(tx.submit(p,frame(p,3,false),5,10,15,t)==A::Submit::Expired);
 assert(tx.submit(p,frame(p,3,false),5,100,5,t)==A::Submit::Queued);
 assert(service.tick(h,p,gate,&Driver::start,&d,6));const auto prior=d.last;
 assert(tx.beginSession(1)&&tx.rearm(true));
 assert(tx.submit(p,frame(p,3,false),7,100,7,t)==A::Submit::Queued);
 assert(h.offerCompletion(p,TxCompletion{prior.ticket,prior.generation,p,true,TxEvidence::NrfAck}));
 assert(!tx.take(p,7,out));assert(service.tick(h,p,gate,&Driver::start,&d,8));
 assert(d.last.ticket==t&&d.last.generation!=prior.generation);
 std::thread foreign([&]{uint32_t v=0;assert(tx.submit(b,frame(b,4,false),8,100,8,v)==A::Submit::Denied);assert(!tx.invalidateSession());});
 foreign.join();assert(tx.invalidateSession());
 assert(tx.submit(p,frame(p,3,false),8,100,8,t)==A::Submit::Denied);

 // Independent PHY lanes can accept traffic from concurrent producers without
 // redirecting a primary frame into the backup queue or vice versa.
 RadioFrameHandoff dual;assert(dual.begin());
 TxRequest primaryRequest{};primaryRequest.link=p;primaryRequest.ticket=101;
 TxRequest backupRequest{};backupRequest.link=b;backupRequest.ticket=202;
 std::thread primaryProducer([&]{assert(dual.primaryTx.offer(primaryRequest));});
 std::thread backupProducer([&]{assert(dual.backupTx.offer(backupRequest));});
 primaryProducer.join();backupProducer.join();
 TxRequest dequeued{};
 assert(dual.takeTx(p,dequeued)&&dequeued.ticket==101&&dequeued.link==p);
 assert(dual.takeTx(b,dequeued)&&dequeued.ticket==202&&dequeued.link==b);
 assert(!dual.fault());

 // Saturation is sticky and isolated per link; losing an ordinary queue entry
 // faults only its PHY lane and cannot fill or corrupt the independent lane.
 RadioFrameHandoff saturated;assert(saturated.begin());
 for(uint32_t i=0;i<4;i++){TxRequest request{};request.ticket=i+1;request.link=p;assert(saturated.primaryTx.offer(request));}
 TxRequest overflow{};overflow.ticket=5;overflow.link=p;
 assert(!saturated.primaryTx.offer(overflow));
 assert(saturated.fault(p)&&!saturated.fault(b));
 RadioFrameHandoff criticalSaturated;assert(criticalSaturated.begin());
 for(uint32_t i=0;i<2;i++){TxRequest request{};request.ticket=i+1;request.link=b;assert(criticalSaturated.backupCritical.offer(request));}
 TxRequest criticalOverflow{};criticalOverflow.ticket=3;criticalOverflow.link=b;
 assert(!criticalSaturated.backupCritical.offer(criticalOverflow));
 assert(criticalSaturated.fault(b)&&!criticalSaturated.fault(p));

 // STOP latches its inhibit immediately while a driver-start callback is in
 // flight. The admitted TX may finish, but STOP admission must return promptly
 // and its caller can retry the same generation after the callback releases.
 TxGenerationGate racingGate;assert(racingGate.transition(1));
 BlockingDriver blocking;std::atomic<int> admission{-1};
 std::thread inFlight([&]{admission.store(static_cast<int>(racingGate.tryAdmit(
     1,&BlockingDriver::start,&blocking)),std::memory_order_release);});
 while(!blocking.entered.load(std::memory_order_acquire))std::this_thread::yield();
 std::atomic<bool> stopFinished{false};bool stopAdmitted=false;
 std::thread stopWriter([&]{stopAdmitted=racingGate.latchStop(2);stopFinished.store(true,std::memory_order_release);});
 const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(500);
 while(!stopFinished.load(std::memory_order_acquire)&&std::chrono::steady_clock::now()<deadline)
  std::this_thread::yield();
 const bool stopWasNonblocking=stopFinished.load(std::memory_order_acquire);
 const bool stopLatchedDuringTx=racingGate.stopped();
 blocking.release.store(true,std::memory_order_release);
 inFlight.join();stopWriter.join();
 assert(stopWasNonblocking&&stopLatchedDuringTx&&!stopAdmitted);
 assert(admission.load(std::memory_order_acquire)==static_cast<int>(TxGenerationGate::Result::Accepted));
 assert(racingGate.latchStop(2)); // retry retained generation after lock release
 assert(racingGate.tryAdmit(1,&BlockingDriver::accept,&blocking)==TxGenerationGate::Result::Stale);
 assert(racingGate.tryAdmit(2,&BlockingDriver::accept,&blocking)==TxGenerationGate::Result::Inhibited);
 assert(racingGate.tryAdmit(2,&BlockingDriver::accept,&blocking,true)==TxGenerationGate::Result::Accepted);
}
