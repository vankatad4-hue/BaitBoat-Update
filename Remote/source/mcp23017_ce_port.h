#pragma once
// R30H-11 remote radio CE on existing MCP23017 @0x21 GPA0.
// The external CE pull-down is necessary for MCP23017 POR high-Z default.
// This is NOT independent RF/motor safety during a stuck MCU or I2C failure.
#include <stdint.h>
class Mcp23017CeBus{
public:
    // Provide a virtual destructor so test/production bus adapters can be deleted safely.
    virtual ~Mcp23017CeBus()=default;
    // Write one register through the implementation's owned I2C transport.
    virtual bool writeReg(uint8_t address,uint8_t reg,uint8_t value)=0;
    // Read one register through the implementation's owned I2C transport.
    virtual bool readReg(uint8_t address,uint8_t reg,uint8_t& value)=0;
};
class Mcp23017CePort{
public:
    // Bind this CE controller to its I2C bus abstraction and fixed expander address.
    explicit Mcp23017CePort(Mcp23017CeBus&bus,uint8_t address=0x21)
        :bus_(bus),address_(address){}
    // Initialize CE safely low and verify output configuration and pin state.
    bool beginLow(); // OLATA low BEFORE output-enable; readback before ready
    // Set CE to the requested level and verify the resulting expander pin state.
    bool write(bool high);
    // Clear readiness and attempt to latch CE low; this is not a hardware fail-safe.
    void disable();  // best effort only when I2C is unresponsive
    // Report whether all CE setup/readback checks currently permit use.
    bool ready()const{return ready_;}
private:
    Mcp23017CeBus&bus_;
    uint8_t address_;
    bool ready_=false;
};
