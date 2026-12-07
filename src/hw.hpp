// Accesso diretto all'hardware GBA (nessuna dipendenza da libgba/libtonc).
#pragma once
#include <stdint.h>

using u8 = uint8_t;   using s8 = int8_t;
using u16 = uint16_t; using s16 = int16_t;
using u32 = uint32_t; using s32 = int32_t;
using vu16 = volatile u16; using vu32 = volatile u32;

#define REG16(a) (*(vu16*)(a))
#define REG32(a) (*(vu32*)(a))

// --- Video -----------------------------------------------------------------
#define REG_DISPCNT   REG16(0x04000000)
#define REG_DISPSTAT  REG16(0x04000004)
#define REG_VCOUNT    REG16(0x04000006)
#define REG_BGCNT(n)  REG16(0x04000008 + 2 * (n))
#define REG_BGHOFS(n) REG16(0x04000010 + 4 * (n))
#define REG_BGVOFS(n) REG16(0x04000012 + 4 * (n))
#define REG_BLDCNT    REG16(0x04000050)
#define REG_BLDALPHA  REG16(0x04000052)
#define REG_BLDY      REG16(0x04000054)

constexpr u16 DCNT_MODE0 = 0, DCNT_OBJ_1D = 1 << 6, DCNT_BLANK = 1 << 7;
constexpr u16 DCNT_BG0 = 1 << 8, DCNT_BG1 = 1 << 9, DCNT_BG2 = 1 << 10, DCNT_OBJ = 1 << 12;
constexpr u16 BG_PRIO(int p) { return (u16)p; }
constexpr u16 BG_CBB(int n)  { return (u16)(n << 2); }
constexpr u16 BG_SBB(int n)  { return (u16)(n << 8); }

#define MEM_PAL_BG   ((vu16*)0x05000000)
#define MEM_PAL_OBJ  ((vu16*)0x05000200)
#define MEM_VRAM     0x06000000u
#define MEM_OAM      ((vu16*)0x07000000)
inline vu16* charBlock(int n)  { return (vu16*)(uintptr_t)(MEM_VRAM + n * 0x4000); }
inline vu16* screenBlock(int n){ return (vu16*)(uintptr_t)(MEM_VRAM + n * 0x800); }
#define MEM_OBJ_TILES ((vu16*)0x06010000)

// Voce di tilemap
constexpr u16 SE(int tile, int pal) { return (u16)((tile & 0x3FF) | (pal << 12)); }

// --- Audio (PSG) -------------------------------------------------------------
#define REG_SND1SWEEP REG16(0x04000060)
#define REG_SND1CNT   REG16(0x04000062)
#define REG_SND1FREQ  REG16(0x04000064)
#define REG_SND2CNT   REG16(0x04000068)
#define REG_SND2FREQ  REG16(0x0400006C)
#define REG_SNDDMGCNT REG16(0x04000080)
#define REG_SNDDSCNT  REG16(0x04000082)
#define REG_SNDSTAT   REG16(0x04000084)

// --- DMA3 ----------------------------------------------------------------------
#define REG_DMA3SAD REG32(0x040000D4)
#define REG_DMA3DAD REG32(0x040000D8)
#define REG_DMA3CNT REG32(0x040000DC)
constexpr u32 DMA_ON = 1u << 31, DMA_32 = 1u << 26;

inline void dmaCopy32(volatile void* dst, const void* src, u32 bytes) {
    REG_DMA3SAD = (u32)(uintptr_t)src;
    REG_DMA3DAD = (u32)(uintptr_t)dst;
    REG_DMA3CNT = DMA_ON | DMA_32 | (bytes >> 2);
    while (REG_DMA3CNT & DMA_ON) {}   // il DMA parte dopo 2 cicli: attendi la fine
}

// --- Input / IRQ / Sistema ---------------------------------------------------
#define REG_KEYINPUT REG16(0x04000130)
#define REG_IE       REG16(0x04000200)
#define REG_IF       REG16(0x04000202)
#define REG_WAITCNT  REG16(0x04000204)
#define REG_IME      REG16(0x04000208)
#define REG_IFBIOS   REG16(0x03007FF8)
#define REG_ISR_MAIN (*(void (**)(void))(0x03007FFC))

enum Key : u16 {
    KEY_A = 1, KEY_B = 2, KEY_SELECT = 4, KEY_START = 8,
    KEY_RIGHT = 16, KEY_LEFT = 32, KEY_UP = 64, KEY_DOWN = 128,
    KEY_R = 256, KEY_L = 512
};

#define IWRAM_CODE __attribute__((section(".iwram"), long_call))
#define EWRAM_BSS  __attribute__((section(".sbss")))

namespace sys {
void init();             // IRQ VBlank, WAITCNT
void vsync();            // VBlankIntrWait (BIOS, a basso consumo)
}
