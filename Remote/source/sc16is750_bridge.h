#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "lora_link_policy.h"

class SC16IS750Bridge : public Stream {
public:
    // Bind the UART bridge to its shared TwoWire peripheral and SC16IS750 address.
    explicit SC16IS750Bridge(TwoWire &wire=Wire, uint8_t address=0x48);
    // Configure the supported application UART profile at 9600 baud.
    bool begin(uint32_t baud=9600);
    // Probe the bridge's line-status register to verify I2C communication.
    bool ping();
    // Commissioning-only; normal UART Stream remains disabled after lock.
    bool lockForCommissioning(const flytec_rtos::E22CommissioningPermit& permit,
                              flytec_rtos::E22IsolationProbe isolation,void* context);
    // Read-only attach to an independently prepared, isolated bridge. Does
    // not call begin or write E22 settings. Fresh offline instance required.
    bool attachOfflineRecovery(const flytec_rtos::E22CommissioningPermit& permit,
                               flytec_rtos::E22IsolationProbe isolation,void* context);
    // Verify/update the E22 baud using a permit-gated bounded commissioning transaction.
    bool commissioningBaudVerified(uint32_t crystalHz,uint32_t baud,uint32_t limitMs);
    // Configure the SC16IS750 GPIO direction before commissioning takes ownership.
    bool setGpioDirection(uint8_t directionMask);
    // Configure GPIO output levels before commissioning takes ownership.
    bool setGpioState(uint8_t outputState);
    // Read GPIO pins, including E22 AUX and mode/reset lines.
    bool readGpio(uint8_t &state);
    // Set E22 M0/M1 pins (configuration is M0=0, M1=1) before commissioning lock.
    bool setE22Mode(bool m0, bool m1); // GPIO0=M0, GPIO1=M1; config is M0=0 M1=1
    // Assert or release E22 reset while normal bridge control remains unlocked.
    bool setE22Reset(bool released);
    // Return the E22 AUX ready level from the expander input.
    bool e22AuxReady();

    // Return the TX FIFO capacity available to the Arduino Stream writer.
    int availableForWrite() override;
    // Return the number of buffered RX bytes without consuming them.
    int available() override;
    // Consume and return the next RX byte, or -1 when unavailable/locked.
    int read() override;
    // Return the next RX byte without consuming it, or -1 when unavailable/locked.
    int peek() override;
    // Wait a bounded interval for the TX FIFO to drain.
    void flush() override;
    // Submit one UART byte and report the byte accepted into the FIFO.
    size_t write(uint8_t value) override;
    // Submit a UART byte range and return the number accepted into the FIFO.
    size_t write(const uint8_t *buffer, size_t size) override;
    using Print::write;

private:
    TwoWire &wire_;
    uint8_t address_;
    int peekByte_;
    uint8_t rxLevelCache_;
    bool ready_;
    bool commissioningLocked_=false,commissioningFault_=false,applicationBeginAttempted_=false;
    flytec_rtos::E22IsolationProbe isolation_=nullptr;void* isolationContext_=nullptr;
    friend class flytec_rtos::E22OfflinePort<SC16IS750Bridge>;
    // Latch a commissioning fault so no further privileged write can proceed.
    void commissioningLatchFault(){commissioningFault_=true;}
    // Supply the monotonic millisecond clock to commissioning helper templates.
    uint32_t commissioningNow()const{return millis();}
    // Yield one millisecond between bounded commissioning polls.
    void commissioningWait(){delay(1);}
    // Adapt the commissioning helper's host-baud check to this bridge instance.
    bool commissioningHostBaud(uint32_t crystal,uint32_t baud,uint32_t limit){return commissioningBaudVerified(crystal,baud,limit);}
    bool commissioningModeMatches(bool config);
    bool commissioningModeVerified(bool config,uint32_t limit);
    bool commissioningRxCount(unsigned& count);
    bool commissioningReadByte(uint8_t& value);
    bool commissioningTxIdle();
    bool commissioningConfigWrite(const uint8_t* cmd,unsigned n);
    bool commissioningAllowed()const;
    bool writeReg(uint8_t reg, uint8_t value);
    bool readReg(uint8_t reg, uint8_t &value);
    size_t writeFifo(const uint8_t *data, size_t length);
    size_t readFifo(uint8_t *data, size_t length);
    uint8_t i2cSubAddress(uint8_t reg) const { return (uint8_t)(reg << 3); }
};
