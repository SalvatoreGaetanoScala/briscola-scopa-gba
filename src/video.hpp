// Rendering a tile (Mode 0).
//
//  BG0  testo/HUD        prio 0  charblock 2  screenblock 28
//  BG1  carte            prio 1  charblock 0  screenblock 29
//  BG2  tavolo (panno)   prio 3  charblock 2  screenblock 30
//  OBJ  carte in volo (prio 1) + cursore (prio 0)
//
// Tutte le 42 grafiche carta (1008 tile) sono caricate UNA volta in VRAM:
// disegnare una carta = scrivere 24 voci di mappa. Le mappe sono copie "ombra"
// in IWRAM, trasferite via DMA solo durante il VBlank e solo se modificate.
#pragma once
#include "hw.hpp"

namespace gfx {

constexpr int CARD_TW = 4, CARD_TH = 6;          // carta = 4x6 tile = 32x48 px
constexpr int GFX_BACK = 40, GFX_SLOT = 41;

enum CardPal : u8 { CP_NORMAL = 0, CP_HILITE = 1, CP_DIM = 2 };
enum TextCol : u8 { TC_WHITE = 1, TC_YELLOW = 2, TC_RED = 3, TC_GRAY = 4 };

// Caratteri speciali nelle stringhe
constexpr char CH_DENARI = '\x01', CH_COPPE = '\x02', CH_SPADE = '\x03', CH_BASTONI = '\x04';
constexpr char CH_LARROW = '\x05', CH_RARROW = '\x06';

void init();
void commit();                  // da chiamare subito dopo il VBlank

// Layer carte
void clearCards();
void drawCard(int tx, int ty, int gfxId, int pal = CP_NORMAL, int row0 = 0, int rows = CARD_TH);
void clearCardRect(int tx, int ty, int w, int h);

// Layer testo
void clearText();
void clearTextRect(int tx, int ty, int w, int h);
int  text(int tx, int ty, const char* s, int col = TC_WHITE);   // ritorna la x finale
int  textNum(int tx, int ty, int n, int col = TC_WHITE, int width = 0);
void textCentered(int ty, const char* s, int col = TC_WHITE);

// Layer tavolo
void drawFelt();
void panel(int tx, int ty, int w, int h);

// Sprite
void hideAllSprites();
void cursor(int x, int y, bool visible);
// Carte in volo: 4 slot, ciascuno = 2 OBJ (32x32 + 32x16)
constexpr int FLY_SLOTS = 4;
void flyLoad(int slot, int gfxId);
void flySet(int slot, int x, int y, int pal = CP_NORMAL);
void flyHide(int slot);

}  // namespace gfx
