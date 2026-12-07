#include "hw.hpp"

// Gestore IRQ minimale: il BIOS salta qui in modalita' ARM, quindi la funzione
// e' compilata ARM e messa in IWRAM (bus a 32 bit, zero wait-state).
extern "C" __attribute__((section(".iwram"), target("arm"), noinline))
void isrMain() {
    u16 f = REG_IE & REG_IF;
    REG_IF = f;          // acknowledge
    REG_IFBIOS |= f;     // necessario per VBlankIntrWait
}

namespace sys {

void init() {
    REG_WAITCNT = 0x4317;            // ROM 3/1 wait + prefetch: codice piu' veloce
    REG_IME = 0;
    REG_ISR_MAIN = isrMain;
    REG_DISPSTAT = REG_DISPSTAT | (1 << 3);  // IRQ su VBlank
    REG_IE = 1;                      // VBlank
    REG_IF = 0xFFFF;
    REG_IME = 1;
}

void vsync() {
    asm volatile("swi 0x05" ::: "r0", "r1", "r2", "r3", "memory");
}

}  // namespace sys
