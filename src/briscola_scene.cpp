// Scena di gioco: Briscola (giocatore vs CPU)
#include "scene.hpp"
#include "briscola.hpp"

using namespace layout;

namespace {

constexpr int ROW = 4;                    // riga delle carte centrali
constexpr int DECK_X = 0, BRISC_X = 5;
constexpr int PLAY_X[2] = {17, 12};      // dove finiscono le carte giocate (TU, CPU)
const char* const kSuitName[4] = {"\x01" "DENARI", "\x02" "COPPE", "\x03" "SPADE", "\x04" "BASTONI"};

struct BriscolaScene : Scene {
    enum Phase : u8 { DEAL, P_SELECT, CPU_WAIT, FLY_PLAY, TRICK_SHOW, FLY_PILE, POST, END, CONFIRM_QUIT };
    Briscola g;
    Flyer fly;
    Phase ph = DEAL;
    int sel = 0, timer = 0, starter = 1;
    int visHand[2] = {0, 0}, hideHand[2] = {-1, -1};
    u8 dq[6]; int dqN = 0, dqI = 0;
    int mover = 0, moveIdx = 0, trickWinner = 0;

    // ------------------------------------------------------------- disegno ----
    int deckShown() const { return g.deck.left() + (dqN - dqI); }
    void drawDeck() {
        gfx::clearCardRect(DECK_X, ROW, 8, gfx::CARD_TH);
        gfx::clearTextRect(DECK_X, ROW - 2, 10, 2);
        int n = deckShown();
        if (n >= 1) {
            gfx::drawCard(BRISC_X, ROW, g.briscola);
            gfx::text(BRISC_X, ROW - 1, "BRISC", gfx::TC_YELLOW);
        } else {
            gfx::drawCard(BRISC_X, ROW, gfx::GFX_SLOT);
        }
        if (n >= 2) {
            gfx::drawCard(DECK_X, ROW, gfx::GFX_BACK);
            gfx::text(DECK_X, ROW - 1, "MAZZO", gfx::TC_GRAY);
            gfx::textNum(DECK_X + 1, ROW - 2, n - 1, gfx::TC_WHITE, 2);
        }
    }
    void drawPlayed(int hlWinner = -1) {
        for (int p = 0; p < 2; p++) {
            gfx::clearCardRect(PLAY_X[p], ROW, 4, gfx::CARD_TH);
            if (g.played[p] != NO_CARD)
                gfx::drawCard(PLAY_X[p], ROW, g.played[p], p == hlWinner ? gfx::CP_HILITE : gfx::CP_NORMAL);
        }
    }
    void drawHand() {
        gfx::clearCardRect(handX(0), HAND_Y - 1, 14, gfx::CARD_TH + 1);
        for (int i = 0; i < visHand[0]; i++) {
            if (i == hideHand[0]) continue;
            bool up = ph == P_SELECT && i == sel;
            gfx::drawCard(handX(i), HAND_Y - (up ? 1 : 0), g.hand[0][i]);
        }
    }
    void drawStats() {
        gfx::clearTextRect(22, 0, 8, 3);
        gfx::text(22, 0, "CPU", gfx::TC_YELLOW);
        gfx::text(22, 1, "PUNTI"); gfx::textNum(28, 1, g.points[1], gfx::TC_WHITE, 2);
        gfx::text(22, 2, "MANI");  gfx::textNum(28, 2, g.tricks[1], gfx::TC_WHITE, 2);
        gfx::clearTextRect(0, 13, 8, 6);
        gfx::text(0, 13, "TU", gfx::TC_YELLOW);
        gfx::text(0, 14, "PUNTI"); gfx::textNum(0, 15, g.points[0], gfx::TC_WHITE, 3);
        gfx::text(0, 16, "MANI");  gfx::textNum(0, 17, g.tricks[0], gfx::TC_WHITE, 3);
        gfx::clearTextRect(22, 13, 8, 6);
        gfx::text(22, 13, "BRISCOLA", gfx::TC_YELLOW);
        gfx::text(22, 14, kSuitName[g.trump]);
        gfx::text(22, 16, "VINCE", gfx::TC_GRAY);
        gfx::text(22, 17, "CON 61", gfx::TC_GRAY);
    }
    void drawAll() {
        gfx::clearText(); gfx::clearCards(); gfx::drawFelt();
        drawDeck(); drawPlayed(); drawHand(); drawCpuHand(visHand[1], hideHand[1]); drawStats();
    }
    void updateCursor() {
        if (ph == P_SELECT) gfx::cursor(handX(sel) * 8 + 8, HAND_Y * 8 - 19 + ((gFrame >> 3) & 1), true);
        else gfx::cursor(0, 0, false);
    }

    // ------------------------------------------------------- pescate ----
    void beginDealQueue() {
        dqI = 0; ph = DEAL;
        launchDeal();
    }
    void launchDeal() {
        if (dqI >= dqN) {
            dqN = dqI = 0;
            fly.hideAll();
            drawDeck(); drawHand(); drawCpuHand(visHand[1]);
            beginTurn();
            return;
        }
        int p = dq[dqI];
        int tx = p == 0 ? handX(visHand[0]) : cpuX(visHand[1]);
        int ty = p == 0 ? HAND_Y : -3;
        int gid = p == 0 ? g.hand[0][visHand[0]] : gfx::GFX_BACK;
        // L'ultima carta pescata e' la briscola scoperta
        int fromX = deckShown() == 1 ? BRISC_X * 8 : DECK_X * 8;
        fly.start(0, gid, fromX, ROW * 8, tx * 8, ty * 8, 10);
        sfx::play(sfx::MOVE);
    }
    void dealLanded() {
        int p = dq[dqI++];
        visHand[p]++;
        if (p == 0) drawHand(); else drawCpuHand(visHand[1]);
        drawDeck();
        fly.hide(0);
        launchDeal();
    }

    // ------------------------------------------------------------ turni ----
    void beginTurn() {
        if (g.trickReady()) {
            trickWinner = g.beats(g.played[g.leader], g.played[g.leader ^ 1]) ? (g.leader ^ 1) : g.leader;
            int pts = briscolaPoints(g.played[0]) + briscolaPoints(g.played[1]);
            char buf[30];
            const char* base = trickWinner == 0 ? "PRENDI TU +" : "PRENDE LA CPU +";
            int k = 0;
            for (const char* s = base; *s; s++) buf[k++] = *s;
            if (pts >= 10) buf[k++] = char('0' + pts / 10);
            buf[k++] = char('0' + pts % 10);
            buf[k] = 0;
            showMsg(buf, trickWinner == 0 ? gfx::TC_YELLOW : gfx::TC_RED);
            drawPlayed(trickWinner);
            sfx::play(trickWinner == 0 ? sfx::TAKE : sfx::PLACE);
            ph = TRICK_SHOW; timer = 50;
            return;
        }
        if (g.over()) { showEnd(); return; }
        if (g.toPlay() == 0) {
            ph = P_SELECT;
            if (sel >= g.hand[0].n) sel = g.hand[0].n - 1;
            if (sel < 0) sel = 0;
            drawHand();
            showMsg(g.played[1] != NO_CARD ? "RISPONDI ALLA CPU" : "TOCCA A TE: APRI LA MANO");
            showHelp("\x05\x06 CARTA  A GIOCA  SEL ESCI");
        } else {
            ph = CPU_WAIT; timer = 34;
            drawHand();
            showMsg("TOCCA ALLA CPU...", gfx::TC_GRAY);
            showHelp("");
        }
    }

    void commitMove(int p, int hi) {
        mover = p; moveIdx = hi;
        hideHand[p] = hi;
        ph = FLY_PLAY;
        if (p == 0) drawHand(); else drawCpuHand(visHand[1], hi);
        int fx = p == 0 ? handX(hi) * 8 : cpuX(hi) * 8;
        int fy = p == 0 ? (HAND_Y - 1) * 8 : -24;
        fly.start(0, g.hand[p][hi], fx, fy, PLAY_X[p] * 8, ROW * 8, 13);
        sfx::play(sfx::PLACE);
    }

    void showEnd() {
        ph = END;
        fly.hideAll();
        gfx::clearText(); gfx::clearCards(); gfx::drawFelt();
        gfx::panel(4, 2, 22, 10);
        int a = g.points[0], b = g.points[1];
        bool win = a > 60, draw = a == 60;
        gfx::textCentered(4, win ? "HAI VINTO!" : draw ? "PAREGGIO!" : "HAI PERSO...",
                          win ? gfx::TC_YELLOW : draw ? gfx::TC_WHITE : gfx::TC_RED);
        gfx::text(8, 7, "TU");  gfx::textNum(16, 7, a, gfx::TC_WHITE, 3);
        gfx::text(8, 8, "CPU"); gfx::textNum(16, 8, b, gfx::TC_WHITE, 3);
        gfx::text(8, 9, "MANI"); gfx::textNum(16, 9, g.tricks[0], gfx::TC_WHITE, 3);
        gfx::text(19, 9, "/20", gfx::TC_GRAY);
        for (int s = 0; s < 4; s++) gfx::drawCard(7 + s * 4, 13, makeCard(s, win ? 1 : 3));
        showHelp("A: RIVINCITA   B: MENU");
        sfx::play(win ? sfx::WIN : sfx::LOSE);
    }

    // ----------------------------------------------------------- scena ----
    void enter() override {
        starter ^= 1;
        g.newGame(starter);
        fly.hideAll();
        sel = 0;
        visHand[0] = visHand[1] = 0;
        hideHand[0] = hideHand[1] = -1;
        dqN = 0;
        for (int i = 0; i < 3; i++) { dq[dqN++] = (u8)starter; dq[dqN++] = (u8)(starter ^ 1); }
        ph = DEAL;
        drawAll();
        showMsg("SI DISTRIBUISCE...", gfx::TC_GRAY);
        beginDealQueue();
    }

    void update() override {
        fly.update();
        switch (ph) {
        case DEAL:
            if (!fly.busy()) dealLanded();
            break;
        case P_SELECT:
            if (input::repeat(KEY_LEFT) && sel > 0) { sel--; sfx::play(sfx::MOVE); drawHand(); }
            if (input::repeat(KEY_RIGHT) && sel < g.hand[0].n - 1) { sel++; sfx::play(sfx::MOVE); drawHand(); }
            if (input::pressed(KEY_A)) commitMove(0, sel);
            else if (input::pressed(KEY_SELECT)) {
                ph = CONFIRM_QUIT;
                showMsg("TORNARE AL MENU? A SI  B NO", gfx::TC_RED);
            }
            break;
        case CONFIRM_QUIT:
            if (input::pressed(KEY_A)) { sfx::play(sfx::BACK); setScene(&gTitle); }
            else if (input::pressed(KEY_B)) beginTurn();
            break;
        case CPU_WAIT:
            if (--timer <= 0) { int hi; g.aiChoose(1, hi, gRng); commitMove(1, hi); }
            break;
        case FLY_PLAY:
            if (fly.busy()) break;
            fly.hide(0);
            g.play(mover, moveIdx);
            hideHand[mover] = -1;
            visHand[mover] = g.hand[mover].n;
            drawPlayed();
            if (mover == 0) drawHand(); else drawCpuHand(visHand[1]);
            ph = POST; timer = 6;
            break;
        case TRICK_SHOW:
            if (--timer > 0) break;
            {
                int ty = trickWinner == 0 ? 170 : -60;
                for (int p = 0; p < 2; p++)
                    fly.start(p, g.played[p], PLAY_X[p] * 8, ROW * 8, 100, ty, 14,
                              p == trickWinner ? gfx::CP_HILITE : gfx::CP_NORMAL);
                g.resolveTrick();
                drawPlayed();
                ph = FLY_PILE;
            }
            break;
        case FLY_PILE:
            if (fly.busy()) break;
            fly.hideAll();
            drawStats();
            if (g.deckHasCards()) {
                Card drawn[2];
                g.drawAfterTrick(trickWinner, drawn);
                dqN = 0;
                dq[dqN++] = (u8)trickWinner;
                dq[dqN++] = (u8)(trickWinner ^ 1);
                showMsg("SI PESCA", gfx::TC_GRAY);
                beginDealQueue();
            } else {
                ph = POST; timer = 4;
            }
            break;
        case POST:
            if (--timer <= 0) beginTurn();
            break;
        case END:
            if (input::pressed(KEY_A)) { sfx::play(sfx::SELECT); setScene(&gBriscolaScene); }
            else if (input::pressed(KEY_B)) { sfx::play(sfx::BACK); setScene(&gTitle); }
            break;
        }
        updateCursor();
    }
};

BriscolaScene sBriscola;
}  // namespace

Scene& gBriscolaScene = sBriscola;
