// Scena di gioco: Scopa (giocatore vs CPU)
#include "scene.hpp"
#include "scopa.hpp"

using namespace layout;

namespace {

constexpr int TABLE_Y = 4;
constexpr int DECK_PX = 8, DECK_PY = -24;

int tableTx(int i, int n) {
    if (n <= 0) return 13;
    int sp = n <= 5 ? 5 : n <= 7 ? 4 : n <= 9 ? 3 : n <= 14 ? 2 : 1;
    int w = (n - 1) * sp + gfx::CARD_TW;
    return (30 - w) / 2 + i * sp;
}

struct ScopaScene : Scene {
    enum Phase : u8 { DEAL, P_SELECT, P_CHOOSE, CPU_WAIT, FLY_PLAY, SHOW_TAKE, FLY_PILE,
                      POST, SUMMARY, MATCH_END, CONFIRM_QUIT };
    Scopa g;
    Flyer fly;
    Phase ph = DEAL;
    int sel = 0;
    u32 opts[Scopa::MAX_OPTS];
    int nopts = 0, optSel = 0;
    int timer = 0;
    int visTable = 0, visHand[2] = {0, 0}, hideHand[2] = {-1, -1};
    u8 dq[10]; int dqN = 0, dqI = 0;           // coda di distribuzione
    int mover = 0, moveIdx = 0; u32 moveMask = 0; Card moveCard = 0;
    Scopa::Result res{};
    ScopaTally tally{};

    // ------------------------------------------------------------- disegno ----
    void drawTable(u32 hl = 0) {
        gfx::clearCardRect(0, TABLE_Y, 30, gfx::CARD_TH);
        int layoutN = ph == DEAL ? g.table.n : visTable;   // durante la distribuzione: posizioni finali
        for (int i = 0; i < visTable; i++)
            gfx::drawCard(tableTx(i, layoutN), TABLE_Y, g.table[i],
                          (hl >> i) & 1 ? gfx::CP_HILITE : gfx::CP_NORMAL);
    }
    void drawHand() {
        gfx::clearCardRect(handX(0), HAND_Y - 1, 14, gfx::CARD_TH + 1);
        bool choosing = ph == P_SELECT || ph == P_CHOOSE;
        for (int i = 0; i < visHand[0]; i++) {
            if (i == hideHand[0]) continue;
            bool up = choosing && i == sel;
            gfx::drawCard(handX(i), HAND_Y - (up ? 1 : 0), g.hand[0][i],
                          up && ph == P_CHOOSE ? gfx::CP_HILITE : gfx::CP_NORMAL);
        }
    }
    int deckShown() const { return g.deck.left() + (dqN - dqI); }
    void drawDeck() {
        gfx::clearCardRect(1, 0, 4, 3);
        gfx::clearTextRect(0, 0, 6, 3);
        int n = deckShown();
        if (n > 0) {
            gfx::drawCard(1, 0, gfx::GFX_BACK, 0, 3, 3);
            gfx::textNum(2, 1, n, gfx::TC_WHITE, 2);
        }
    }
    void drawStats() {
        gfx::clearTextRect(22, 0, 8, 3);
        gfx::text(22, 0, "CPU", gfx::TC_YELLOW);
        gfx::text(22, 1, "PRESE"); gfx::textNum(28, 1, g.taken[1].n, gfx::TC_WHITE, 2);
        gfx::text(22, 2, "SCOPE"); gfx::textNum(28, 2, g.scope[1], gfx::TC_WHITE, 2);
        gfx::clearTextRect(0, 13, 8, 6);
        gfx::text(0, 13, "TU", gfx::TC_YELLOW);
        gfx::text(0, 14, "PRESE"); gfx::textNum(0, 15, g.taken[0].n, gfx::TC_WHITE, 3);
        gfx::text(0, 16, "SCOPE"); gfx::textNum(0, 17, g.scope[0], gfx::TC_WHITE, 3);
        gfx::clearTextRect(23, 13, 7, 6);
        gfx::text(23, 13, "PUNTI", gfx::TC_YELLOW);
        gfx::text(23, 14, "TU");  gfx::textNum(27, 14, g.score[0], gfx::TC_WHITE, 2);
        gfx::text(23, 15, "CPU"); gfx::textNum(27, 15, g.score[1], gfx::TC_WHITE, 2);
        gfx::text(23, 17, "A 11", gfx::TC_GRAY);
    }
    void drawAll() {
        gfx::clearText(); gfx::clearCards(); gfx::drawFelt();
        drawTable(); drawHand(); drawCpuHand(visHand[1], hideHand[1]); drawDeck(); drawStats();
    }
    void updateCursor() {
        if (ph == P_SELECT || ph == P_CHOOSE) {
            int bob = (gFrame >> 3) & 1;
            gfx::cursor(handX(sel) * 8 + 8, HAND_Y * 8 - 19 + bob, true);
        } else {
            gfx::cursor(0, 0, false);
        }
    }

    // --------------------------------------------------- distribuzione ----
    void startHand() {
        g.newHand();
        dqN = 0;
        for (int i = 0; i < 4; i++) dq[dqN++] = (u8)i;
        queueHands();
        visTable = 0; visHand[0] = visHand[1] = 0;
        beginDeal();
    }
    void queueHands() {
        int first = g.dealer ^ 1;
        for (int i = 0; i < 3; i++) { dq[dqN++] = (u8)(10 + first); dq[dqN++] = (u8)(10 + (first ^ 1)); }
    }
    void startRedeal() {
        g.dealHands();
        dqN = 0;
        queueHands();
        visHand[0] = visHand[1] = 0;
        beginDeal();
    }
    void beginDeal() {
        dqI = 0; ph = DEAL; sel = 0;
        hideHand[0] = hideHand[1] = -1;
        drawAll();
        showMsg(g.deck.left() >= 30 ? "SI DISTRIBUISCE..." : "NUOVE CARTE", gfx::TC_GRAY);
        launchDeal();
    }
    void launchDeal() {
        if (dqI >= dqN) {
            visTable = g.table.n; visHand[0] = g.hand[0].n; visHand[1] = g.hand[1].n;
            fly.hideAll();
            drawAll();
            beginTurn();
            return;
        }
        int e = dq[dqI], tx, ty, gid;
        if (e < 10) { tx = tableTx(e, 4); ty = TABLE_Y; gid = g.table[e]; }
        else if (e == 10) { tx = handX(visHand[0]); ty = HAND_Y; gid = g.hand[0][visHand[0]]; }
        else { tx = cpuX(visHand[1]); ty = -3; gid = gfx::GFX_BACK; }
        fly.start(0, gid, DECK_PX, DECK_PY, tx * 8, ty * 8, 9);
        sfx::play(sfx::MOVE);
    }
    void dealLanded() {
        int e = dq[dqI++];
        if (e < 10) { visTable++; drawTable(); }
        else if (e == 10) { visHand[0]++; drawHand(); }
        else { visHand[1]++; drawCpuHand(visHand[1]); }
        drawDeck();
        fly.hide(0);
        launchDeal();
    }

    // ------------------------------------------------------------ turni ----
    void beginTurn() {
        if (g.handOver()) { finishHand(); return; }
        if (g.needRedeal()) { startRedeal(); return; }
        if (g.turn == 0) {
            ph = P_SELECT;
            if (sel >= g.hand[0].n) sel = g.hand[0].n - 1;
            if (sel < 0) sel = 0;
            refreshSelect();
            showHelp("\x05\x06 CARTA  A GIOCA  SEL ESCI");
        } else {
            ph = CPU_WAIT; timer = 36;
            drawHand();
            showMsg("TOCCA ALLA CPU...", gfx::TC_GRAY);
            showHelp("");
        }
    }
    void refreshSelect() {
        nopts = g.captures(g.hand[0][sel], opts);
        drawHand();
        drawTable(nopts ? opts[0] : 0);
        if (nopts == 0)      showMsg("NESSUNA PRESA: LA CALI");
        else if (nopts == 1) showMsg("A: PRENDI LE CARTE IN GIALLO", gfx::TC_YELLOW);
        else                 showMsg("PIU' PRESE POSSIBILI", gfx::TC_YELLOW);
    }
    void refreshChoose() {
        drawTable(opts[optSel]);
        char buf[32] = "\x05 PRESA 1/1 \x06   B ANNULLA";
        buf[8] = char('1' + optSel);
        buf[10] = char('0' + (nopts > 9 ? 9 : nopts));
        showMsg(buf, gfx::TC_YELLOW);
    }

    void commitMove(int p, int hi, u32 mask) {
        mover = p; moveIdx = hi; moveMask = mask; moveCard = g.hand[p][hi];
        hideHand[p] = hi;
        if (p == 0) { ph = FLY_PLAY; drawHand(); }
        else drawCpuHand(visHand[1], hi);
        int fx = p == 0 ? handX(hi) * 8 : cpuX(hi) * 8;
        int fy = p == 0 ? (HAND_Y - 1) * 8 : -24;
        int tx, ty = TABLE_Y * 8;
        if (mask) {
            int first = 0;
            while (!(mask & (1u << first))) first++;
            tx = tableTx(first, visTable) * 8 + 4; ty += 6;
            drawTable(mask);
        } else {
            tx = tableTx(visTable, visTable + 1) * 8;
        }
        fly.start(0, moveCard, fx, fy, tx, ty, 14);
        char lab[3]; cardLabel(moveCard, lab);
        char buf[30];
        const char* who = p == 0 ? "GIOCHI " : "CPU GIOCA ";
        int k = 0;
        for (const char* s = who; *s; s++) buf[k++] = *s;
        buf[k++] = lab[0]; buf[k++] = lab[1];
        const char* tail = mask ? " E PRENDE" : "";
        for (const char* s = tail; *s; s++) buf[k++] = *s;
        buf[k] = 0;
        showMsg(buf, p == 0 ? gfx::TC_WHITE : gfx::TC_RED);
        sfx::play(sfx::PLACE);
        ph = FLY_PLAY;
    }

    void applyPlay() {
        res = g.play(mover, moveIdx, moveMask);
        hideHand[mover] = -1;
        visTable = g.table.n; visHand[0] = g.hand[0].n; visHand[1] = g.hand[1].n;
        if (sel >= visHand[0]) sel = visHand[0] ? visHand[0] - 1 : 0;
        drawTable(); drawHand(); drawCpuHand(visHand[1]); drawStats();
    }

    // ------------------------------------------------------- fine mano ----
    void finishHand() {
        g.finishHand(tally);
        ph = SUMMARY;
        fly.hideAll();
        gfx::clearCards(); gfx::clearText(); gfx::drawFelt();
        gfx::panel(0, 0, 30, 19);
        gfx::textCentered(1, "FINE SMAZZATA", gfx::TC_YELLOW);
        gfx::text(16, 3, "TU", gfx::TC_YELLOW);
        gfx::text(22, 3, "CPU", gfx::TC_YELLOW);
        auto row = [&](int y, const char* label, int a, int b, int pa, int pb) {
            gfx::text(2, y, label);
            gfx::textNum(15, y, a, pa ? gfx::TC_YELLOW : gfx::TC_WHITE, 3);
            gfx::textNum(22, y, b, pb ? gfx::TC_YELLOW : gfx::TC_WHITE, 3);
        };
        row(5, "CARTE", tally.cards[0], tally.cards[1], tally.pCards[0], tally.pCards[1]);
        row(6, "DENARI", tally.denari[0], tally.denari[1], tally.pDenari[0], tally.pDenari[1]);
        gfx::text(2, 7, "SETTEBELLO");
        gfx::text(15, 7, tally.settebello[0] ? " SI" : "  -", tally.pSette[0] ? gfx::TC_YELLOW : gfx::TC_WHITE);
        gfx::text(22, 7, tally.settebello[1] ? " SI" : "  -", tally.pSette[1] ? gfx::TC_YELLOW : gfx::TC_WHITE);
        row(8, "PRIMIERA", tally.primiera[0], tally.primiera[1], tally.pPrim[0], tally.pPrim[1]);
        row(9, "SCOPE", tally.scope[0], tally.scope[1], tally.scope[0], tally.scope[1]);
        row(11, "PUNTI MANO", tally.total[0], tally.total[1], 0, 0);
        row(13, "TOTALE", g.score[0], g.score[1], g.score[0] > g.score[1], g.score[1] > g.score[0]);
        gfx::text(2, 16, "IN GIALLO I PUNTI VINTI", gfx::TC_GRAY);
        showHelp("A: CONTINUA");
        sfx::play(sfx::TAKE);
    }

    void showMatchEnd() {
        ph = MATCH_END;
        int w = g.matchWinner();
        gfx::clearText(); gfx::clearCards(); gfx::drawFelt();
        gfx::panel(4, 3, 22, 9);
        gfx::textCentered(5, w == 0 ? "HAI VINTO!" : "HAI PERSO...", w == 0 ? gfx::TC_YELLOW : gfx::TC_RED);
        gfx::text(9, 8, "TU");  gfx::textNum(12, 8, g.score[0], gfx::TC_WHITE, 2);
        gfx::text(15, 8, "CPU"); gfx::textNum(19, 8, g.score[1], gfx::TC_WHITE, 2);
        // il settebello come trofeo
        gfx::drawCard(13, 13, w == 0 ? SETTEBELLO : gfx::GFX_BACK);
        showHelp("A: RIVINCITA   B: MENU");
        sfx::play(w == 0 ? sfx::WIN : sfx::LOSE);
    }

    // ----------------------------------------------------------- scena ----
    void enter() override {
        g.newMatch();
        fly.hideAll();
        startHand();
    }

    void update() override {
        fly.update();
        switch (ph) {
        case DEAL:
            if (!fly.busy()) dealLanded();
            break;
        case P_SELECT:
            if (input::repeat(KEY_LEFT) && sel > 0) { sel--; sfx::play(sfx::MOVE); refreshSelect(); }
            if (input::repeat(KEY_RIGHT) && sel < g.hand[0].n - 1) { sel++; sfx::play(sfx::MOVE); refreshSelect(); }
            if (input::pressed(KEY_A)) {
                if (nopts <= 1) commitMove(0, sel, nopts ? opts[0] : 0);
                else { ph = P_CHOOSE; optSel = 0; drawHand(); refreshChoose(); sfx::play(sfx::SELECT); }
            } else if (input::pressed(KEY_SELECT)) {
                ph = CONFIRM_QUIT;
                showMsg("TORNARE AL MENU? A SI  B NO", gfx::TC_RED);
            }
            break;
        case P_CHOOSE:
            if (input::repeat(KEY_LEFT))  { optSel = (optSel + nopts - 1) % nopts; sfx::play(sfx::MOVE); refreshChoose(); }
            if (input::repeat(KEY_RIGHT)) { optSel = (optSel + 1) % nopts; sfx::play(sfx::MOVE); refreshChoose(); }
            if (input::pressed(KEY_A)) commitMove(0, sel, opts[optSel]);
            else if (input::pressed(KEY_B)) { ph = P_SELECT; sfx::play(sfx::BACK); refreshSelect(); }
            break;
        case CONFIRM_QUIT:
            if (input::pressed(KEY_A)) { sfx::play(sfx::BACK); setScene(&gTitle); }
            else if (input::pressed(KEY_B)) { ph = P_SELECT; refreshSelect(); }
            break;
        case CPU_WAIT:
            if (--timer <= 0) {
                int hi; u32 m;
                g.aiChoose(1, hi, m, gRng);
                commitMove(1, hi, m);
            }
            break;
        case FLY_PLAY:
            if (fly.busy()) break;
            if (moveMask) { ph = SHOW_TAKE; timer = 26; sfx::play(sfx::TAKE); }
            else { fly.hide(0); applyPlay(); ph = POST; timer = 10; }
            break;
        case SHOW_TAKE:
            if (--timer > 0) break;
            {
                int sx = fly.tw[0].x(), sy = fly.tw[0].y();
                applyPlay();
                fly.start(0, moveCard, sx, sy, -40, mover == 0 ? 120 : -50, 14);
                ph = FLY_PILE;
            }
            break;
        case FLY_PILE:
            if (fly.busy()) break;
            fly.hide(0);
            if (res.scopa) {
                showMsg(mover == 0 ? "*** SCOPA! ***" : "*** SCOPA DELLA CPU ***", gfx::TC_YELLOW);
                sfx::play(sfx::SCOPA);
                timer = 80;
            } else {
                timer = 8;
            }
            ph = POST;
            break;
        case POST:
            if (--timer <= 0) beginTurn();
            break;
        case SUMMARY:
            if (input::pressed(KEY_A)) {
                sfx::play(sfx::SELECT);
                if (g.matchWinner() >= 0) showMatchEnd();
                else startHand();
            }
            break;
        case MATCH_END:
            if (input::pressed(KEY_A)) { sfx::play(sfx::SELECT); setScene(&gScopaScene); }
            else if (input::pressed(KEY_B)) { sfx::play(sfx::BACK); setScene(&gTitle); }
            break;
        }
        updateCursor();
    }
};

ScopaScene sScopa;
}  // namespace

Scene& gScopaScene = sScopa;
