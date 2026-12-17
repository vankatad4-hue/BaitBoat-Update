#pragma once
#include <stdint.h>

// Choose the fitted breakout oscillator at build time. Register readback
// cannot identify a crystal, so never guess the frequency from an I2C ACK.
#ifndef FLYTEC_SC16IS750_XTAL_HZ
#define FLYTEC_SC16IS750_XTAL_HZ 1843200UL
#endif

// NXP SC16IS750 TXLVL (0x08) returns FREE slots, not bytes occupied.
// 0x40 means empty TX FIFO; 0x00 means full. Invalid reads fail closed.
namespace r30h_sc16 {
static_assert(FLYTEC_SC16IS750_XTAL_HZ == 1843200UL || FLYTEC_SC16IS750_XTAL_HZ == 14745600UL,
              "Unsupported SC16IS750 oscillator");
constexpr uint32_t XTAL_HZ = FLYTEC_SC16IS750_XTAL_HZ;
constexpr uint32_t START_BAUD = 9600;
constexpr uint16_t START_DIVISOR = XTAL_HZ / (16U * START_BAUD);
static_assert(START_DIVISOR * 16U * START_BAUD == XTAL_HZ, "Inexact SC16IS750 startup baud");

// Configure only the initial 8N1 profile. Registers 0 and 1 alias THR and
// IER when DLAB is clear, so verify the bank before touching either latch.
// Always attempt to leave the divisor bank, even after an ambiguous NACK.
template<class Read, class Write>
bool setupStartupBaud(uint32_t baud, Read read, Write write) {
    if (baud != START_BAUD) return false;
    constexpr uint8_t lcr = 3, mcr = 4, ier = 1, dll = 0, dlh = 1;
    const auto setChecked = [&](uint8_t reg, uint8_t value) {
        uint8_t actual = 0;
        return write(reg, value) && read(reg, actual) && actual == value;
    };
    // Explicitly clear any stale DLAB before disabling interrupts and
    // selecting divide-by-one. Reject a prescaler that did not clear.
    if (!setChecked(lcr, 0x03) || !setChecked(ier, 0) || !setChecked(mcr, 0)) return false;
    const bool configured = setChecked(lcr, 0x83) &&
                            setChecked(dll, uint8_t(START_DIVISOR)) &&
                            setChecked(dlh, uint8_t(START_DIVISOR >> 8));
    const bool restored = setChecked(lcr, 0x03);
    return configured && restored;
}

constexpr uint8_t FIFO_CAPACITY = 64;
// IODir uses 1=output, 0=input. M0/M1/reset outputs; AUX and unused pins inputs.
constexpr uint8_t E22_GPIO_OUTPUT_MASK = 0x0B;
static_assert((E22_GPIO_OUTPUT_MASK&0x04U)==0,"AUX must remain an input");
inline uint8_t freeTxSlots(uint8_t txlvl) {
    return txlvl <= FIFO_CAPACITY ? txlvl : 0;
}
inline bool txFifoEmpty(uint8_t txlvl) {
    return txlvl == FIFO_CAPACITY;
}
} // namespace r30h_sc16
