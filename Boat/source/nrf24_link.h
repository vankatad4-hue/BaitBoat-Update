#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>
#include "radio_protocol.h"

class NRF24Link {
public:
    // Bind CE/CSN pins, SPI peripheral and channel before any hardware initialization.
    NRF24Link(int cePin,int csnPin,SPIClass *spiBus,uint8_t channel=76,int sck=-1,int miso=-1,int mosi=-1);
    // Configure the role-specific pipes and initialize the RF24 hardware.
    bool begin(bool remoteRole);
    // Owner only, after successful hardware initialization. RF inactivity unverified.
    void shutdownInitialized();
    // Stop admitting traffic and clear queued RX without changing RF24 power state.
    void disableAdmission(){ready_=false;rxHead_=rxTail_=rxQueueCount_=0;} // owner only; does not stop RF
    // Service pending TX and drain a bounded batch of validated RX frames.
    void update();
    // Start one frame transmission and report whether it entered the hardware TX path.
    bool sendFrame(const RadioFrame &frame);
    // Pop one validated software-queued frame after update() has serviced the radio.
    bool receiveFrame(RadioFrame &frame);
    // Report initialized software readiness for new traffic.
    bool ready() const { return ready_; }
    // Report whether an RF24 transmission awaits its completion indication.
    bool txPending() const { return txPending_; }
    // Return the local result of the most recently completed transmission.
    bool lastTxSuccess() const { return lastTxSuccess_; }
    // Return the number of frames admitted to the RF24 transmit path.
    uint32_t txCount() const { return txCount_; }
    // Return the number of CRC-checked frames queued from the RF24 receive path.
    uint32_t rxCount() const { return rxCount_; }
    // Return the number of failed or timed-out local transmissions.
    uint32_t txFailCount() const { return txFailCount_; }
    // Owner-task diagnostic only: full queue observations, not lost frames.
    uint32_t rxFullPollCount() const { return rxFullPollCount_; }
private:
    uint32_t rxFullPollCount_=0;
    RF24 radio_;
    SPIClass *spiBus_;
    int cePin_,csnPin_;
    uint8_t channel_;
    int spiSck_,spiMiso_,spiMosi_;
    bool ready_,txPending_,lastTxSuccess_;
    uint32_t txCount_,rxCount_,txFailCount_;
    // Software-only transport lock. This is NOT a physical STOP watchdog.
    static constexpr uint32_t TX_PENDING_TIMEOUT_MS = 120U;
    uint32_t txStartedAtMs_ = 0;
    RadioFrame rxQueue_[4];
    uint8_t rxHead_,rxTail_,rxQueueCount_;
    const uint8_t *txAddress_;
    const uint8_t *rxAddress_;
};
