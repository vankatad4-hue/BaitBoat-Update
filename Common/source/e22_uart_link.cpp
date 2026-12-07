#include "e22_uart_link.h"
#include <string.h>

// Fixed configuration-mode transaction for the current provisional profile.
// Keep the write and readback bytes identical so both endpoints share one source.
static const uint8_t E22_WRITE_CMD[12]={0xC0,0x00,0x09,0x00,0x00,0x00,0x67,0xC3,0x12,0x00,0x00,0x00};
static const uint8_t E22_WRITE_ACK[12]={0xC1,0x00,0x09,0x00,0x00,0x00,0x67,0xC3,0x12,0x00,0x00,0x00};
static const uint8_t E22_READ_CMD[3]={0xC1,0x00,0x09};
static constexpr size_t E22_CONFIG_STALE_DRAIN_LIMIT=64U;

// Store the endpoint's UART callbacks and start with no accepted TX or RX state.
E22UartLink::E22UartLink(Stream &uart,E22SetModeFn mode,E22AuxReadyFn aux,E22ResetFn reset,void *ctx,E22TxCapacityFn capacityFn)
 : uart_(uart),modeFn_(mode),auxFn_(aux),resetFn_(reset),context_(ctx),capacityFn_(capacityFn),configured_(false),
   auxReadyNow_(false),rxIndex_(0),rxHead_(0),rxTail_(0),rxQueueCount_(0),
   txCount_(0),rxCount_(0),rejectedDutyCount_(0) {
    memset(rxBuffer_,0,sizeof(rxBuffer_)); memset(rxQueue_,0,sizeof(rxQueue_));
}
// Send one setup command, drain stale bytes, then compare the bounded reply.
// This function is blocking and is only valid during explicit setup/commissioning.
bool E22UartLink::configCommand(const uint8_t *cmd,size_t length,const uint8_t *expected,size_t expectedLen,uint32_t timeout){
    // Discard only a bounded amount of stale input before the setup command.
    // Continuous UART noise must not trap worker startup before its timeout.
    size_t drained=0;
    while(drained<E22_CONFIG_STALE_DRAIN_LIMIT && uart_.available()){
        if(uart_.read()<0)break;
        ++drained;
    }
    if(uart_.available())return false;
    if(uart_.write(cmd,length)!=length) return false;
    uart_.flush();
    uint8_t response[16]; size_t n=0; const uint32_t start=millis();
    while((uint32_t)(millis()-start)<timeout && n<expectedLen){
        while(uart_.available() && n<expectedLen) response[n++]=(uint8_t)uart_.read();
        if(n==expectedLen) break;
        delay(1);
    }
    if(n!=expectedLen) return false;
    return memcmp(response,expected,expectedLen)==0;
}
// Switch to config mode, write and read back the provisional radio profile,
// then always request transparent mode before returning to the application.
bool E22UartLink::configureEU868TestProfile(){
    // Do not reset the UART TX state while a possible transmission is
    // outstanding/uncertain. Reconfiguration must not erase its charge.
    if(airtime_.pending()||txState_.pending()||txState_.fault()||managedTxActive_)return false;
    configured_=false;
    txState_.reset();rxIndex_=rxHead_=rxTail_=rxQueueCount_=0;
    if(!modeFn_ || !auxFn_) return false;
    if(resetFn_){resetFn_(false,context_);delay(5);resetFn_(true,context_);delay(20);}
    modeFn_(false,true,context_); // M1=1, M0=0 configuration mode
    const uint32_t waitStart=millis();
    while(!auxFn_(context_) && (uint32_t)(millis()-waitStart)<500) delay(1);
    if(!auxFn_(context_)) { modeFn_(false,false,context_); return false; }
    const bool writeOK=configCommand(E22_WRITE_CMD,sizeof(E22_WRITE_CMD),E22_WRITE_ACK,sizeof(E22_WRITE_ACK),250);
    const bool readOK=writeOK && configCommand(E22_READ_CMD,sizeof(E22_READ_CMD),E22_WRITE_ACK,sizeof(E22_WRITE_ACK),250);
    modeFn_(false,false,context_); // transparent normal mode even on failed config
    const uint32_t normalStart=millis();
    while(!auxFn_(context_) && (uint32_t)(millis()-normalStart)<500) delay(1);
    configured_=writeOK && readOK && auxFn_(context_);
    auxReadyNow_=configured_;
    return configured_;
}
// Poll AUX/TX state and consume at most 32 UART bytes per call. This keeps RX
// work bounded so the owner can service its watchdog and primary radio too.
void E22UartLink::update(){
    auxReadyNow_=auxFn_?auxFn_(context_):false;
    const uint32_t now=millis();
    txState_.poll(now,auxReadyNow_);
    // LocalReady is NOT a measured RF end. Legacy is still RF-locked;
    // the future adaptive driver binding adds the commissioned tail.
    if(airtime_.pending()&&txState_.outcome()==flytec_rtos::E22TxState::Outcome::LocalReady)
        airtime_.finish(now);
    if(txState_.fault()){configured_=false;rxIndex_=rxHead_=rxTail_=rxQueueCount_=0;return;}
    if(!configured_)return;
    // Bound UART work per tick: a busy backup link must not starve the
    // independent watchdog service, motor lease or primary nRF poll.
    uint8_t processed=0;
    while(processed<32U && rxQueueCount_<4U && uart_.available()){
        const int value=uart_.read();if(value<0)break;
        parserByte((uint8_t)value);++processed;
    }
    if(rxQueueCount_==4U && rxFullPollCount_!=UINT32_MAX) ++rxFullPollCount_;
}
// Resynchronize on the frame marker, validate CRC, and enqueue only whole frames.
// Queue overflow drops the newest frame and is exposed by rxFullPollCount().
void E22UartLink::parserByte(uint8_t v){
    if(rxIndex_==0){if(v==RADIO_FRAME_MAGIC0) rxBuffer_[rxIndex_++]=v;return;}
    if(rxIndex_==1){if(v==RADIO_FRAME_MAGIC1) rxBuffer_[rxIndex_++]=v;else {rxIndex_=(v==RADIO_FRAME_MAGIC0)?1:0;}return;}
    rxBuffer_[rxIndex_++]=v;
    if(rxIndex_>=RADIO_FRAME_SIZE){
        RadioFrame f; memcpy(&f,rxBuffer_,sizeof(f)); rxIndex_=0;
        if(f.magic[0]==RADIO_FRAME_MAGIC0 && f.magic[1]==RADIO_FRAME_MAGIC1 &&
           radio_crc16((const uint8_t*)&f,offsetof(RadioFrame,crc16))==f.crc16){
            if(rxQueueCount_<4){rxQueue_[rxTail_]=f;rxTail_=(uint8_t)((rxTail_+1U)%4U);++rxQueueCount_;++rxCount_;}
        }
    }
}
// Legacy boolean wrapper; the owner must call update() separately to poll RX/AUX.
bool E22UartLink::sendFrame(const RadioFrame &frame,uint32_t now){
    // Owner schedules update explicitly; admission never consumes RX bytes.
    return trySendFrame(frame,now)==Admission::Accepted;
}
// Detailed legacy admission result; use the managed seam after exclusive binding.
E22UartLink::Admission E22UartLink::trySendFrame(const RadioFrame &frame,uint32_t now){
    return trySendFrameImpl(frame,now,false);
}
// Bind exactly one adaptive airtime manager, and only before prior charges,
// active TX, or a transport fault can be lost by switching accounting models.
bool E22UartLink::bindManagedAdmission(){
    if(managedAdmissionBound_||txState_.pending()||txState_.fault()||airtime_.hasCharges())return false;
    managedAdmissionBound_=true;
    return true;
}
// Private manager-only write entry. Direct writes are denied after binding.
E22UartLink::Admission E22UartLink::trySendFrameManaged(const RadioFrame &frame,uint32_t now){
    if(!managedAdmissionBound_)return Admission::Unavailable;
    return trySendFrameImpl(frame,now,true);
}
// Release the driver-side TX latch only after the manager's RF-tail guard ends.
void E22UartLink::finishManagedAdmission(){
    if(managedAdmissionBound_&&managedTxActive_&&!txState_.pending()&&!txState_.fault())managedTxActive_=false;
}
// Validate all local no-write conditions before charging; then charge legacy
// airtime or latch managed TX before the UART write can become ambiguous.
E22UartLink::Admission E22UartLink::trySendFrameImpl(const RadioFrame &frame,uint32_t now,bool managed){
    if(managedAdmissionBound_!=managed)return Admission::Unavailable;
    if(txState_.fault())return Admission::Uncertain;
    if(!configured_)return Admission::Unavailable;
    if(!auxReadyNow_ || txState_.pending())return Admission::Busy;
    if(frame.magic[0]!=RADIO_FRAME_MAGIC0 || frame.magic[1]!=RADIO_FRAME_MAGIC1)return Admission::Invalid;
    if(capacityFn_ && capacityFn_(context_)<sizeof(frame))return Admission::Busy;
    if(!managed){
        // Charge before a possible write; ambiguous writes are never refunded.
        if(!airtime_.reserve(now,EST_AIRTIME_MS,MAX_AIRTIME_PER_HOUR_MS)){
            if(rejectedDutyCount_!=UINT32_MAX)++rejectedDutyCount_;
            return Admission::DutyLimited;
        }
    }else managedTxActive_=true; // held through the manager's RF-tail guard
    const size_t n=uart_.write((const uint8_t*)&frame,sizeof(frame));
    if(n!=sizeof(frame)){
        txState_.uncertain();configured_=false;rxIndex_=rxHead_=rxTail_=rxQueueCount_=0;
        return Admission::Uncertain;
    }
    ++txCount_;txState_.accepted(millis());
    return Admission::Accepted;
}
// Remove one complete software-validated frame from the bounded RX queue.
bool E22UartLink::receiveFrame(RadioFrame &frame){
    if(!configured_||rxQueueCount_==0) return false;
    frame=rxQueue_[rxHead_];rxHead_=(uint8_t)((rxHead_+1U)%4U);--rxQueueCount_;return true;
}
