#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "sc18is606_port.h"
// Adapter reuses board-owned Wire; never calls Wire.begin()/setClock().
class Sc18is606WireIo final : public Sc18is606Io {
public:
    // Bind bridge transactions to the board-owned TwoWire peripheral.
    explicit Sc18is606WireIo(TwoWire&wire):wire_(wire){}
    // Implement owner-gated bridge I2C writes without reinitializing the shared bus.
    bool write(uint8_t addr,const uint8_t*bytes,size_t count) override;
    // Implement bounded bridge I2C reads without reinitializing the shared bus.
    bool read(uint8_t addr,uint8_t*bytes,size_t count) override;
    // Supply the wrapping millisecond clock used for software transaction limits.
    uint32_t tickMs() const override{return millis();}
    // Yield using Arduino delay between bounded I2C retry attempts.
    void pauseMs(unsigned duration) override{delay(duration);}
private:
    TwoWire&wire_;
};
