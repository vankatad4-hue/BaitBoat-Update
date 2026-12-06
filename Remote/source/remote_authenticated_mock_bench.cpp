// R30H-124J isolated authenticated mock: no Wire, display, RF or actuators.
#if defined(FLYTEC_AUTHENTICATED_MOCK_BENCH) && FLYTEC_AUTHENTICATED_MOCK_BENCH
#include <Arduino.h>
#include "radio_session_platform.h"
#include "remote_authenticated_mock_app.h"
#include "remote_mock_peer.h"
#include "remote_exclusive_runtime.h"
#include "remote_i2c_request_scheduler.h"
#include "remote_i2c_phy_service.h"
#include "dual_phy_worker.h"
#include "nrf_phy_adapter.h"
#include "e22_phy_adapter.h"
using namespace flytec_rtos;
using D=RemoteI2cDispatcher;using S=RemoteI2cRequestScheduler;
constexpr auto P=D::Operation::PollPrimary,B=D::Operation::PollBackup;
static RemoteMockPeer peer(radioPlatformHmac);
struct Inbox{
 RadioFrame frame{};bool pending=false,statusDue=false;
 // Ask the synthetic peer to exchange a frame and track any required ACK status phase.
 void send(const RadioFrame& f,bool backup){
  pending=peer.exchange(f,frame,backup,millis());
  statusDue=pending&&frame.type==RADIO_MSG_ACK;
 }
 // Deliver one pending synthetic response, inserting the mock status phase when needed.
 bool receive(RadioFrame& out,bool backup){
  if(!pending&&statusDue){statusDue=false;pending=peer.status(frame,backup,millis());return false;}
  if(!pending)return false;
  out=frame;pending=false;return true;
 }
};
struct MockNrf{
 Inbox inbox;bool active=true,pending=false;
 // Report whether the synthetic primary transport has been enabled.
 bool ready()const{return active;}
 // Report whether the current mock primary send awaits its update pass.
 bool txPending()const{return pending;}
 // Report synthetic primary transmit readiness as its local completion result.
 bool lastTxSuccess()const{return active;}
 // Complete the current mock primary transmission on the next service pass.
 void update(){pending=false;}
 // Receive the next frame from the mock peer on its primary-link profile.
 bool receiveFrame(RadioFrame& f){return inbox.receive(f,false);}
 // Queue one frame for the mock peer when primary transport is idle.
 bool sendFrame(const RadioFrame& f){if(!active||pending)return false;pending=true;inbox.send(f,false);return true;}
};
struct MockE22{
 enum class Admission{Accepted,Busy,DutyLimited,Invalid,Unavailable,Uncertain};
 Inbox inbox;E22TxState state;bool active=true;
 // Report whether mock backup transport is active and its airtime state is healthy.
 bool configured()const{return active&&!state.fault();}
 // Report deactivation or airtime-policy fault for the simulated backup transport.
 bool transportFault()const{return !active||state.fault();}
 // Report whether the simulated LoRa airtime state has an admitted send pending.
 bool txPending()const{return state.pending();}
 // Report readiness only when configured and not transmitting.
 bool ready()const{return configured()&&!txPending();}
 // Return the mock airtime state machine's last local outcome.
 E22TxState::Outcome txOutcome()const{return state.outcome();}
 // Advance mock duty-cycle timing using a synthetic healthy AUX signal.
 void update(){state.poll(millis(),true);}
 // Receive one synthetic backup-link frame when TX state is idle.
 bool receiveFrame(RadioFrame& f){return !state.pending()&&inbox.receive(f,true);}
 // Admit one backup frame if active and idle, then exchange it with the synthetic peer.
 Admission trySendFrame(const RadioFrame& f,uint32_t now){
  if(!active)return Admission::Unavailable;
  if(state.pending())return Admission::Busy;
  state.accepted(now);inbox.send(f,true);return Admission::Accepted;
 }
};
// Supply Arduino millisecond time to the mock worker and scheduler.
static uint32_t clockMs(){return millis();}
// Supply Arduino microsecond time to the mock transport scheduler.
static uint32_t clockUs(){return micros();}
static D dispatcher(clockUs);static S scheduler(dispatcher);
static RadioFrameHandoff handoff;static TxGenerationGate gate;static RemoteRadioOwner owner;
static RemoteAsyncTx tx(owner,handoff,gate);
// Synthetic RF profile only; never copied to a physical worker configuration.
static const LoRaAirtimeProfile mockProfile=[](){LoRaAirtimeProfile p;p.commissioned=true;return p;}();
static LoRaAirtimePolicy mockBudget;
static RemoteAuthenticatedMockApp app(owner,handoff,tx,LoRaOwnerTiming::fromProfile(mockProfile,true));
static MockNrf nrf;static MockE22 lora;
static NrfPhyAdapter<MockNrf> primary(nrf);
static E22AdaptiveAdmission<MockE22> admission(lora,mockBudget,20,true);
static E22PhyAdapter<MockE22> backup(lora,admission);
static RemoteI2cPhyService<decltype(primary),decltype(backup)> phy(dispatcher,primary,backup,handoff,gate);
static DualPhyWorker<S> worker(scheduler,clockMs);
static RemoteWorkerRuntime<decltype(worker),decltype(phy)> runtime(worker,phy);
static RemoteExclusiveRuntime<decltype(runtime)> exclusive(owner,handoff,runtime);
// Configure the synthetic LoRa budget, dispatcher and authenticated peer application.
static bool init(void*){return mockBudget.configure(mockProfile,millis(),true)&&dispatcher.begin()&&app.initialize(peer.root(),radioPlatformHmac);}
// Retire the mock authenticated application when exclusive worker ownership ends.
static void revoke(void*){app.retire(millis());}
static bool running=false,first=false,primaryConfirmed=false,second=false,backupSeen=false;
static uint32_t start=0;
// Stop the mock runtime and print the final primary/backup session acceptance result.
static void finish(bool pass){
 exclusive.requestStop();worker.stop();running=false;
 Serial.printf("R30H-124J primary=%u backup=%u retired=%u %s\n",
  unsigned(primaryConfirmed),unsigned(backupSeen),unsigned(!owner.worker()&&exclusive.exited()),pass&&!owner.worker()&&exclusive.exited()?"PASS":"FAIL");
}
// Start the isolated mock runtime on its required owner core and begin the timeout clock.
void setup(){
 Serial.begin(115200);
 if(xPortGetCoreID()!=1||!bindRemoteI2cOwner()||!exclusive.begin(true,&init,&revoke,nullptr)){Serial.println("FAIL startup");return;}
 start=millis();running=true;
}
// Drive session establishment, primary STOP, primary loss, backup STOP and bounded timeout checks.
void loop(){
 if(!running){delay(20);return;}
 const uint32_t now=millis();
 const bool pFault=scheduler.status(P)==S::State::Fault,bFault=scheduler.status(B)==S::State::Fault;
 if(!exclusive.tick(now,pFault,bFault)){
  finish(backupSeen&&pFault&&bFault);return;
 }
 if(exclusive.permit()&&!app.tick(now,radioPlatformNonce(),pFault,bFault)){finish(false);return;}
 if(app.established()&&!first){first=app.requestStop(17,now);if(!first){finish(false);return;}}
 if(first&&!primaryConfirmed&&app.confirmed()){primaryConfirmed=true;nrf.active=false;}
 if(primaryConfirmed&&pFault&&!second){second=app.requestStop(18,now);if(!second){finish(false);return;}}
 if(second&&app.backupConfirmed()){
  if(app.confirmed()||peer.lastStop()!=18){finish(false);return;}
  backupSeen=true;lora.active=false;
 }
 if(uint32_t(now-start)>=16000U){finish(false);return;}
 delay(1);
}
#endif
