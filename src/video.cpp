#include "video.hpp"
#include "gfx/assets.hpp"

namespace gfx {
namespace {

constexpr int SB_TEXT = 28, SB_CARDS = 29, SB_FELT = 30;
constexpr int VIS_ROWS = 20;                      // righe visibili (160/8)
constexpr int UI_FONT0 = 0, UI_SUIT0 = 64, UI_ARROW_L = 68, UI_ARROW_R = 69;
constexpr int UI_FELT0 = 70, UI_PANEL0 = 72;
constexpr int PALBANK_FELT = 3, PALBANK_FONT0 = 3;   // TextCol 1..4 -> banco 4..7
constexpr int OBJ_FLY_TILE0 = 32;

alignas(4) u16 sText[32 * 32];
alignas(4) u16 sCards[32 * 32];
alignas(4) u16 sFelt[32 * 32];
alignas(4) u16 sOam[128 * 4];
bool dText, dCards, dFelt;

inline void put(u16* m, int x, int y, u16 v) {
    if ((unsigned)x < 32 && (unsigned)y < 32) m[y * 32 + x] = v;
}

void setObj(int i, u16 a0, u16 a1, u16 a2) {
    sOam[i * 4 + 0] = a0; sOam[i * 4 + 1] = a1; sOam[i * 4 + 2] = a2;
}

}  // namespace

void init() {
    REG_DISPCNT = DCNT_BLANK;
    // Palette: BG banchi 0-2 carte, 3 panno, 4-7 font; OBJ 0-2 carte, 3 cursore
    dmaCopy32(MEM_PAL_BG, kCardPal, sizeof(kCardPal));
    dmaCopy32(MEM_PAL_BG + 16 * 3, kUiPal, sizeof(kUiPal));
    dmaCopy32(MEM_PAL_OBJ, kCardPal, sizeof(kCardPal));
    dmaCopy32(MEM_PAL_OBJ + 16 * 3, kCursorPal, sizeof(kCursorPal));
    MEM_PAL_BG[0] = 0x1D83;                                  // backdrop verde scuro
    // Tile
    dmaCopy32(charBlock(0), kCardTiles, sizeof(kCardTiles));   // 31.5 KB: cb 0-1
    for (int i = kCardTileCount * 16; i < 1024 * 16; i++) charBlock(0)[i] = 0;  // tile vuote
    dmaCopy32(charBlock(2), kUiTiles, sizeof(kUiTiles));
    dmaCopy32(MEM_OBJ_TILES, kCursorTiles, sizeof(kCursorTiles));

    REG_BGCNT(0) = BG_PRIO(0) | BG_CBB(2) | BG_SBB(SB_TEXT);
    REG_BGCNT(1) = BG_PRIO(1) | BG_CBB(0) | BG_SBB(SB_CARDS);
    REG_BGCNT(2) = BG_PRIO(3) | BG_CBB(2) | BG_SBB(SB_FELT);
    for (int i = 0; i < 3; i++) { REG_BGHOFS(i) = 0; REG_BGVOFS(i) = 0; }

    clearText(); clearCards(); drawFelt();
    for (int i = 0; i < 128; i++) setObj(i, 0x0200, 0, 0);
    commit();
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;
}

void commit() {
    constexpr u32 bytes = 32 * VIS_ROWS * 2;
    if (dText)  { dmaCopy32(screenBlock(SB_TEXT), sText, bytes);   dText = false; }
    if (dCards) { dmaCopy32(screenBlock(SB_CARDS), sCards, bytes); dCards = false; }
    if (dFelt)  { dmaCopy32(screenBlock(SB_FELT), sFelt, bytes);   dFelt = false; }
    dmaCopy32(MEM_OAM, sOam, sizeof(sOam));
}

// ---- carte -----------------------------------------------------------------
void clearCards() {
    for (auto& v : sCards) v = 0x03FF;       // tile 1023: vuota (oltre le 1008 usate)
    dCards = true;
}

void clearCardRect(int tx, int ty, int w, int h) {
    for (int y = ty; y < ty + h; y++)
        for (int x = tx; x < tx + w; x++) put(sCards, x, y, 0x03FF);
    dCards = true;
}

void drawCard(int tx, int ty, int gfxId, int pal, int row0, int rows) {
    int base = gfxId * CARD_TW * CARD_TH + row0 * CARD_TW;
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < CARD_TW; c++)
            put(sCards, tx + c, ty + r, SE(base + r * CARD_TW + c, pal));
    dCards = true;
}

// ---- testo -----------------------------------------------------------------
void clearText() {
    for (auto& v : sText) v = 0;
    dText = true;
}

void clearTextRect(int tx, int ty, int w, int h) {
    for (int y = ty; y < ty + h; y++)
        for (int x = tx; x < tx + w; x++) put(sText, x, y, 0);
    dText = true;
}

int text(int tx, int ty, const char* s, int col) {
    int x = tx;
    for (; *s; s++) {
        unsigned char ch = (unsigned char)*s;
        if (ch == '\n') { ty++; x = tx; continue; }
        u16 e;
        if (ch >= 1 && ch <= 4)        e = SE(UI_SUIT0 + ch - 1, 0);     // icone seme
        else if (ch == 5)              e = SE(UI_ARROW_L, PALBANK_FONT0 + col);
        else if (ch == 6)              e = SE(UI_ARROW_R, PALBANK_FONT0 + col);
        else {
            if (ch >= 'a' && ch <= 'z') ch -= 32;
            if (ch < 32 || ch > 95) ch = '?';
            e = SE(UI_FONT0 + ch - 32, PALBANK_FONT0 + col);
        }
        put(sText, x++, ty, e);
    }
    dText = true;
    return x;
}

int textNum(int tx, int ty, int n, int col, int width) {
    char buf[12]; int i = 11; buf[i] = 0;
    bool neg = n < 0; unsigned v = neg ? -n : n;
    do { buf[--i] = char('0' + v % 10); v /= 10; } while (v);
    if (neg) buf[--i] = '-';
    while (11 - i < width) buf[--i] = ' ';
    return text(tx, ty, buf + i, col);
}

void textCentered(int ty, const char* s, int col) {
    int n = 0;
    for (const char* p = s; *p && *p != '\n'; p++) n++;
    text((30 - n) / 2, ty, s, col);
}

// ---- tavolo ----------------------------------------------------------------
void drawFelt() {
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++)
            sFelt[y * 32 + x] = SE(UI_FELT0 + (((x * 7) ^ (y * 13)) & 1), PALBANK_FELT);
    dFelt = true;
}

void panel(int tx, int ty, int w, int h) {
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int cx = x == 0 ? 0 : (x == w - 1 ? 2 : 1);
            int cy = y == 0 ? 0 : (y == h - 1 ? 2 : 1);
            put(sFelt, tx + x, ty + y, SE(UI_PANEL0 + cy * 3 + cx, PALBANK_FELT));
        }
    dFelt = true;
}

// ---- sprite ----------------------------------------------------------------
void hideAllSprites() {
    for (int i = 0; i < 9; i++) setObj(i, 0x0200, 0, 0);
}

void cursor(int x, int y, bool visible) {
    if (!visible) { setObj(0, 0x0200, 0, 0); return; }
    setObj(0, (u16)(y & 0xFF), (u16)((x & 0x1FF) | (1 << 14)), (u16)(0 | (0 << 10) | (3 << 12)));
}

void flyLoad(int slot, int gfxId) {
    dmaCopy32(MEM_OBJ_TILES + (OBJ_FLY_TILE0 + slot * 24) * 16,
              kCardTiles + gfxId * 24 * 8, 24 * 32);
}

void flySet(int slot, int x, int y, int pal) {
    u16 tile = (u16)(OBJ_FLY_TILE0 + slot * 24);
    u16 a2 = (u16)((1 << 10) | (pal << 12));
    setObj(1 + slot * 2, (u16)(y & 0xFF), (u16)((x & 0x1FF) | (2 << 14)), (u16)(tile | a2));
    setObj(2 + slot * 2, (u16)(((y + 32) & 0xFF) | (1 << 14)), (u16)((x & 0x1FF) | (2 << 14)),
           (u16)((tile + 16) | a2));
}

void flyHide(int slot) {
    setObj(1 + slot * 2, 0x0200, 0, 0);
    setObj(2 + slot * 2, 0x0200, 0, 0);
}

}  // namespace gfx
