// Input, RNG, audio e animazioni: piccoli servizi condivisi.
#pragma once
#include "hw.hpp"

// ---- Input con autorepeat ---------------------------------------------------
namespace input {
void poll();
bool pressed(u16 k);     // premuto in questo frame
bool held(u16 k);
bool repeat(u16 k);      // premuto + autorepeat (per i cursori)
}

// ---- RNG xorshift32 -------------------------------------------------------------
struct Rng {
    u32 s = 0x9E3779B9u;
    void seed(u32 v) { s = v ? v : 0x9E3779B9u; }
    u32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    int range(int n) { return (int)(((uint64_t)next() * (u32)n) >> 32); }
};
extern Rng gRng;
extern u32 gFrame;

// ---- Effetti sonori (canale PSG 1 + 2) -----------------------------------------
namespace sfx {
enum Id : u8 { MOVE, SELECT, BACK, PLACE, TAKE, SCOPA, WIN, LOSE };
void init();
void play(Id id);
void update();           // una volta per frame
}

// ---- Tween per le carte in volo -------------------------------------------------
struct Tween {
    s16 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    u8 t = 0, dur = 0;
    void start(int ax, int ay, int bx, int by, int frames) {
        x0 = (s16)ax; y0 = (s16)ay; x1 = (s16)bx; y1 = (s16)by; t = 0; dur = (u8)frames;
    }
    bool step() { if (t < dur) t++; return t >= dur; }   // true = finito
    bool done() const { return t >= dur; }
    int k() const {   // smoothstep 0..256
        int u = dur ? (t * 256) / dur : 256;
        return (u * u * (768 - 2 * u)) >> 16;
    }
    int x() const { return x0 + ((x1 - x0) * k() >> 8); }
    int y() const { return y0 + ((y1 - y0) * k() >> 8); }
};
