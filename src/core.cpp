#include "core.hpp"

Rng gRng;
u32 gFrame;

// ---- input --------------------------------------------------------------------
namespace input {
namespace {
u16 cur, prev, rep;
u8 timer;
}
void poll() {
    prev = cur;
    cur = (u16)(~REG_KEYINPUT & 0x03FF);
    u16 dirs = cur & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN);
    rep = cur & ~prev;
    if (dirs && dirs == (prev & dirs)) {
        if (++timer >= 18) { timer = 14; rep |= dirs; }
    } else {
        timer = 0;
    }
}
bool pressed(u16 k) { return (cur & ~prev & k) != 0; }
bool held(u16 k)    { return (cur & k) != 0; }
bool repeat(u16 k)  { return (rep & k) != 0; }
}  // namespace input

// ---- audio ----------------------------------------------------------------------
namespace sfx {
namespace {
struct Note { u16 hz; u8 frames; };
// Sequenze brevi; hz = 0 -> pausa, frames = 0 -> fine
const Note kMove[]   = {{880, 2}, {0, 0}};
const Note kSelect[] = {{988, 3}, {1319, 4}, {0, 0}};
const Note kBack[]   = {{659, 3}, {494, 4}, {0, 0}};
const Note kPlace[]  = {{392, 3}, {0, 0}};
const Note kTake[]   = {{523, 3}, {659, 3}, {784, 5}, {0, 0}};
const Note kScopa[]  = {{784, 5}, {988, 5}, {1175, 5}, {1568, 12}, {0, 0}};
const Note kWin[]    = {{523, 8}, {659, 8}, {784, 8}, {1047, 20}, {0, 0}};
const Note kLose[]   = {{392, 10}, {370, 10}, {349, 10}, {330, 24}, {0, 0}};
const Note* const kAll[] = {kMove, kSelect, kBack, kPlace, kTake, kScopa, kWin, kLose};

const Note* seq = nullptr;
u8 left = 0;

void tone(u16 hz) {
    if (!hz) { REG_SND1CNT = 0; REG_SND1FREQ = 0x8000; return; }
    REG_SND1CNT = (u16)((12 << 12) | (0 << 11) | (2 << 8) | (2 << 6));  // vol 12, decay, duty 50%
    REG_SND1FREQ = (u16)(0x8000 | (2048 - 131072 / hz));
}
}  // namespace

void init() {
    REG_SNDSTAT = 0x80;          // audio master on
    REG_SNDDMGCNT = 0x1177;      // ch1 su L/R, volume max
    REG_SNDDSCNT = 0x0002;       // PSG 100%
    REG_SND1SWEEP = 0x0008;      // sweep off
}

void play(Id id) {
    seq = kAll[id];
    left = seq->frames;
    tone(seq->hz);
}

void update() {
    if (!seq) return;
    if (left && --left) return;
    seq++;
    if (!seq->frames) { seq = nullptr; return; }
    left = seq->frames;
    tone(seq->hz);
}
}  // namespace sfx
