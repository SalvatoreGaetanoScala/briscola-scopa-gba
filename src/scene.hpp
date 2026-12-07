// Scene del gioco + utilita' di layout condivise.
#pragma once
#include "hw.hpp"
#include "core.hpp"
#include "video.hpp"
#include "cards.hpp"

struct Scene {
    virtual void enter() {}
    virtual void update() {}
};

void setScene(Scene* s);          // effettivo dal frame successivo
Scene* currentScene();
void applySceneChange();

extern Scene& gTitle;
extern Scene& gScopaScene;
extern Scene& gBriscolaScene;
extern Scene& gRulesScene;

// ---- Layout comune (in tile) ---------------------------------------------------
namespace layout {
constexpr int HAND_Y = 13;                         // mano del giocatore (6 righe)
constexpr int handX(int i) { return 8 + i * 5; }
constexpr int CPU_Y = 0;                           // si vedono solo 3 righe del dorso
constexpr int cpuX(int i) { return 9 + i * 4; }
constexpr int MSG_Y = 10;
constexpr int HELP_Y = 19;
}

// ---- Carte in volo (sprite) ------------------------------------------------------
struct Flyer {
    Tween tw[gfx::FLY_SLOTS];
    bool on[gfx::FLY_SLOTS] = {};
    void start(int slot, int gfxId, int x0, int y0, int x1, int y1, int frames, int pal = 0) {
        gfx::flyLoad(slot, gfxId);
        tw[slot].start(x0, y0, x1, y1, frames);
        on[slot] = true;
        gfx::flySet(slot, x0, y0, pal);
    }
    bool busy() const {
        for (int i = 0; i < gfx::FLY_SLOTS; i++) if (on[i] && !tw[i].done()) return true;
        return false;
    }
    void update() {
        for (int i = 0; i < gfx::FLY_SLOTS; i++)
            if (on[i]) { tw[i].step(); gfx::flySet(i, tw[i].x(), tw[i].y()); }
    }
    void hide(int slot) { on[slot] = false; gfx::flyHide(slot); }
    void hideAll() { for (int i = 0; i < gfx::FLY_SLOTS; i++) hide(i); }
};

// Riga messaggio centrale
void showMsg(const char* s, int col = gfx::TC_WHITE, int row = layout::MSG_Y);
void showHelp(const char* s);
// Mano della CPU (dorsi, mezzi fuori schermo)
void drawCpuHand(int n, int hidden = -1);
