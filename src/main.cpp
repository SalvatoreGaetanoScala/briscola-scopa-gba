// Carte Siciliane - Scopa & Briscola per Game Boy Advance
#include "scene.hpp"

namespace {
Scene* sCur = nullptr;
Scene* sNext = nullptr;
}

void setScene(Scene* s) { sNext = s; }
Scene* currentScene() { return sCur; }
void applySceneChange() {
    if (!sNext) return;
    sCur = sNext; sNext = nullptr;
    gfx::clearText(); gfx::clearCards(); gfx::drawFelt(); gfx::hideAllSprites();
    sCur->enter();
}

void showMsg(const char* s, int col, int row) {
    gfx::clearTextRect(0, row, 30, 1);
    gfx::textCentered(row, s, col);
}

void showHelp(const char* s) {
    gfx::clearTextRect(0, layout::HELP_Y, 30, 1);
    gfx::textCentered(layout::HELP_Y, s, gfx::TC_GRAY);
}

void drawCpuHand(int n, int hidden) {
    gfx::clearCardRect(layout::cpuX(0), 0, 12, 3);
    for (int i = 0; i < n; i++)
        if (i != hidden) gfx::drawCard(layout::cpuX(i), layout::CPU_Y, gfx::GFX_BACK, 0, 3, 3);
}

// ============================================================== TITOLO ==========
namespace {
struct TitleScene : Scene {
    int sel = 0;
    int t = 0;
    void drawMenu() {
        static const char* items[3] = {"SCOPA", "BRISCOLA", "REGOLE"};
        for (int i = 0; i < 3; i++) {
            gfx::clearTextRect(9, 13 + i, 14, 1);
            if (i == sel) {
                gfx::text(9, 13 + i, "\x06", gfx::TC_YELLOW);
                gfx::text(11, 13 + i, items[i], gfx::TC_YELLOW);
            } else {
                gfx::text(11, 13 + i, items[i], gfx::TC_WHITE);
            }
        }
    }
    void enter() override {
        gfx::panel(5, 0, 20, 4);
        gfx::textCentered(1, "CARTE SICILIANE", gfx::TC_YELLOW);
        gfx::textCentered(2, "SCOPA E BRISCOLA", gfx::TC_WHITE);
        // I quattro assi a ventaglio
        for (int s = 0; s < 4; s++) gfx::drawCard(6 + s * 5, 5, makeCard(s, 1));
        gfx::panel(7, 12, 16, 5);
        drawMenu();
        showHelp("SU/GIU: SCEGLI   A: GIOCA");
        t = 0;
    }
    void update() override {
        t++;
        if (input::repeat(KEY_UP))   { sel = (sel + 2) % 3; sfx::play(sfx::MOVE); drawMenu(); }
        if (input::repeat(KEY_DOWN)) { sel = (sel + 1) % 3; sfx::play(sfx::MOVE); drawMenu(); }
        // piccolo "respiro": l'asso selezionato pulsa ogni mezzo secondo
        if ((t & 31) == 0) {
            int s = (t >> 5) & 3;
            for (int i = 0; i < 4; i++)
                gfx::drawCard(6 + i * 5, 5, makeCard(i, 1), i == s ? gfx::CP_HILITE : gfx::CP_NORMAL);
        }
        if (input::pressed(KEY_A | KEY_START)) {
            gRng.seed(gFrame * 2654435761u ^ (u32)REG_VCOUNT << 16);
            sfx::play(sfx::SELECT);
            setScene(sel == 0 ? &gScopaScene : sel == 1 ? &gBriscolaScene : &gRulesScene);
        }
    }
};

// ============================================================== REGOLE ==========
struct RulesScene : Scene {
    int page = 0;
    static constexpr int PAGES = 4;
    void draw() {
        gfx::clearText();
        static const char* const kPages[PAGES] = {
            "SCOPA\n\n"
            "GIOCA UNA CARTA: PRENDI\n"
            "CARTE DI PARI VALORE O LA\n"
            "CUI SOMMA E' UGUALE.\n"
            "SE C'E' UNA CARTA UGUALE\n"
            "DEVI PRENDERE QUELLA.\n"
            "SVUOTI IL TAVOLO = SCOPA!\n\n"
            "F=8  C=9  R=10",
            "SCOPA - PUNTI\n\n"
            "CARTE      PIU' DI 20\n"
            "DENARI     PIU' DI 5\n"
            "SETTEBELLO IL 7 \x01\n"
            "PRIMIERA   7>6>A>5>4>3>2\n"
            "SCOPE      1 PUNTO L'UNA\n\n"
            "VINCE CHI ARRIVA A 11.",
            "BRISCOLA\n\n"
            "LA CARTA SOTTO IL MAZZO\n"
            "DECIDE IL SEME DI BRISCOLA.\n"
            "NON SERVE RISPONDERE AL\n"
            "SEME. VINCE LA CARTA PIU'\n"
            "FORTE DEL SEME DI USCITA,\n"
            "O LA BRISCOLA PIU' ALTA.",
            "BRISCOLA - PUNTI\n\n"
            "ASSO   11    TRE     10\n"
            "RE      4    CAVALLO  3\n"
            "FANTE   2    ALTRE    0\n\n"
            "TOTALE 120: VINCE CHI\n"
            "FA PIU' DI 60 PUNTI.",
        };
        gfx::text(2, 2, kPages[page]);
        char buf[8] = {'0', '/', '4', 0};
        buf[0] = char('1' + page);
        gfx::text(26, 17, buf, gfx::TC_GRAY);
        showHelp("\x05\x06 PAGINA   B: MENU");
    }
    void enter() override { page = 0; gfx::panel(0, 0, 30, 19); draw(); }
    void update() override {
        if (input::repeat(KEY_RIGHT) && page < PAGES - 1) { page++; sfx::play(sfx::MOVE); draw(); }
        if (input::repeat(KEY_LEFT) && page > 0) { page--; sfx::play(sfx::MOVE); draw(); }
        if (input::pressed(KEY_B | KEY_START)) { sfx::play(sfx::BACK); setScene(&gTitle); }
    }
};

TitleScene sTitle;
RulesScene sRules;
}  // namespace

Scene& gTitle = sTitle;
Scene& gRulesScene = sRules;

int main() {
    sys::init();
    gfx::init();
    sfx::init();
    setScene(&gTitle);
    for (;;) {
        sys::vsync();
        gfx::commit();          // VBlank: mappe e OAM in VRAM
        sfx::update();
        input::poll();
        gFrame++;
        applySceneChange();
        currentScene()->update();
    }
}
