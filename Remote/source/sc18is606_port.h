#pragma once
// R30H-11: NXP SC18IS606 I2C->SPI transport. NO ESP SPI or GPIO allocation.
// Pure interface for deterministic host fault tests. Never assumes hardware signoff.
#include <stddef.h>
#include <stdint.h>
#include "mcp23017_ce_port.h"

class Sc18is606Io {
public:
    // Provide virtual destruction for host and board-specific I2C adapters.
    virtual ~Sc18is606Io() = default;
    // Write one bounded I2C transaction to the bridge address.
    virtual bool write(uint8_t address,const uint8_t*bytes,size_t count)=0;
    // Read one bounded I2C transaction from the bridge address.
    virtual bool read(uint8_t address,uint8_t*bytes,size_t count)=0;
    // Return a monotonic wrapping millisecond clock for software operation budgets.
    virtual uint32_t tickMs() const=0; // monotonically wrapping millisecond timer
    // Yield briefly between bounded bridge retry attempts.
    virtual void pauseMs(unsigned duration)=0;
};
class Sc18is606Port {
public:
    // Bind I2C/CE adapters and the bridge address for this transport instance.
    explicit Sc18is606Port(Sc18is606Io& io,Mcp23017CePort& ce,uint8_t address=0x28)
        :io_(io),ce_(ce),address_(address){}
    // Verify safe-low CE and bridge identity, then configure its SPI interface.
    bool begin();             // verifies CE-low on MCP23017 then bridge identity
    // Set external nRF CE using MCP23017 GPA0, separate from bridge SS2.
    bool ce(bool high);      // MCP23017@0x21 GPA0, NOT bridge SS2
    // Exchange a bounded full-duplex SPI payload on bridge SS0.
    bool transfer(const uint8_t*tx,uint8_t*rx,size_t size); // SS0 -> nRF CSN
    // Report whether bridge configuration remains trusted for transactions.
    bool ready() const{return ready_;}
    // Revoke readiness and request best-effort MCP23017 CE low.
    void disable();           // best-effort MCP CE low; I2C failure untrusted
    static constexpr uint8_t DEFAULT_ADDRESS=0x28;
    static constexpr uint8_t SS0_SELECT=0x01;
    static constexpr size_t MAX_TRANSFER=33; // command + 32-byte RF payload
    // Software elapsed-time guard, NOT an MCU/physical bus watchdog.
    // A single blocking Wire call may exceed this value before returning.
    static constexpr uint32_t OPERATION_BUDGET_MS=12;
private:
    bool command(const uint8_t*data,size_t count,bool retry);
    bool fetch(uint8_t*data,size_t count);
    Sc18is606Io& io_;
    Mcp23017CePort& ce_;
    uint8_t address_;
    bool ready_=false;
};
