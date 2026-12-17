#include "../source/sc16is750_fifo_budget.h"
#include <cassert>
#include <cstdint>
#include <iostream>

// Model both banks so a write to THR instead of DLL fails the test. A failed
// write may reach the device even if the host misses its acknowledgement.
struct StartupBus {
    uint8_t lcr = 0x83, mcr = 0x80, ier = 1, dll = 0, dlh = 1;
    unsigned operations = 0, failAt = 0, corruptAt = 0;

    // Map the three control registers and the two DLAB aliases only.
    uint8_t& cell(uint8_t reg) {
        if (reg == 3) return lcr;
        if (reg == 4) return mcr;
        if (reg == 1) return (lcr & 0x80) ? dlh : ier;
        assert(reg == 0 && (lcr & 0x80));
        return dll;
    }

    // Exercise the same initialization helper used by the physical bridge.
    bool start(uint32_t baud = 9600) {
        return r30h_sc16::setupStartupBaud(baud,
            [this](uint8_t reg, uint8_t& value) {
                value = cell(reg);
                if (++operations == corruptAt) value ^= 1;
                return operations != failAt;
            },
            [this](uint8_t reg, uint8_t value) {
                cell(reg) = value;
                return ++operations != failAt;
            });
    }
};

int main() {
    using namespace r30h_sc16;
    StartupBus bus;
    assert(!bus.start(115200) && !bus.start(0) && !bus.operations);
    assert(bus.start() && bus.lcr == 3 && !bus.mcr && !bus.ier && !bus.dlh);
    assert(bus.dll == (XTAL_HZ == 1843200UL ? 12 : 96));
    for (unsigned i = 1; i <= bus.operations; ++i) {
        StartupBus fault;
        fault.failAt = i;
        assert(!fault.start() && fault.lcr == 3);
        if (i % 2 == 0) {
            StartupBus mismatch;
            mismatch.corruptAt = i;
            assert(!mismatch.start() && mismatch.lcr == 3);
        }
    }
    std::cout << "SC16IS750 9600 baud startup passed at " << XTAL_HZ << " Hz (host-only)\n";
    static_assert(FIFO_CAPACITY == 64, "SC16IS750 TX FIFO depth");
    // TXLVL=64: FIFO empty, ALL 64 bytes may be queued; before R30H writeFifo
    // incorrectly computed 64 - TXLVL and could not send any E22 frame.
    assert(freeTxSlots(0x40) == 64);
    assert(txFifoEmpty(0x40));
    assert(freeTxSlots(0x3F) == 63);
    assert(freeTxSlots(0x20) == 32);
    assert(freeTxSlots(0x01) == 1);
    assert(freeTxSlots(0x00) == 0);
    assert(!txFifoEmpty(0x00)); // full is NOT drained
    // Unexpected bit7/high data must NOT wrap and authorize a write.
    assert(freeTxSlots(0x41) == 0);
    assert(freeTxSlots(0xFF) == 0);
    assert(!txFifoEmpty(0xFF));
    std::cout << "R30H SC16IS750 TXLVL semantics passed (host-only)\n";
}
