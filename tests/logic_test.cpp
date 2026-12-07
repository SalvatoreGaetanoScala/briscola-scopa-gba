// Test della logica di gioco su PC (g++): IA contro IA, verifica invarianti.
//   g++ -std=c++17 -O2 -Isrc tests/logic_test.cpp src/scopa.cpp src/briscola.cpp -o logic_test && ./logic_test
#include <cstdio>
#include <cstdlib>
#include "scopa.hpp"
#include "briscola.hpp"

Rng gRng;
u32 gFrame;

#define CHECK(c) do { if (!(c)) { printf("FALLITO: %s (riga %d)\n", #c, __LINE__); exit(1); } } while (0)

static int countScopa(const Scopa& g) {
    int n = g.table.n + g.deck.left() + g.hand[0].n + g.hand[1].n + g.taken[0].n + g.taken[1].n;
    return n;
}

int main() {
    // --- regole di presa ---
    {
        Scopa g; g.table.clear();
        g.table.push(makeCard(COPPE, 3)); g.table.push(makeCard(SPADE, 4)); g.table.push(makeCard(DENARI, 7));
        u32 o[16];
        int n = g.captures(makeCard(BASTONI, 7), o);
        CHECK(n == 1 && o[0] == 4u);              // c'e' un 7: obbligo di prendere il 7
        g.table.removeAt(2);
        n = g.captures(makeCard(BASTONI, 7), o);
        CHECK(n == 1 && o[0] == 3u);              // 3+4
        n = g.captures(makeCard(BASTONI, 2), o);
        CHECK(n == 0);
    }
    // --- briscola: confronto ---
    {
        Briscola b; b.trump = SPADE;
        CHECK(b.beats(makeCard(COPPE, 3), makeCard(COPPE, 1)) == 1);
        CHECK(b.beats(makeCard(COPPE, 1), makeCard(COPPE, 3)) == 0);
        CHECK(b.beats(makeCard(COPPE, 1), makeCard(SPADE, 2)) == 1);
        CHECK(b.beats(makeCard(COPPE, 2), makeCard(DENARI, 1)) == 0);
    }
    // --- partite simulate ---
    int scopaWins[2] = {0, 0}, totalScope = 0;
    for (int seed = 1; seed <= 2000; seed++) {
        gRng.seed(seed * 7919);
        Scopa g; g.newMatch();
        int hands = 0;
        while (g.matchWinner() < 0 && hands < 100) {
            g.newHand(); hands++;
            CHECK(countScopa(g) == 40);
            while (!g.handOver()) {
                if (g.needRedeal()) g.dealHands();
                int p = g.turn, hi; u32 m;
                g.aiChoose(p, hi, m, gRng);
                u32 o[16]; int n = g.captures(g.hand[p][hi], o);
                bool legal = (n == 0 && m == 0);
                for (int i = 0; i < n; i++) legal |= o[i] == m;
                CHECK(legal);
                g.play(p, hi, m);
                CHECK(countScopa(g) == 40);
            }
            ScopaTally t; g.finishHand(t);
            CHECK(t.cards[0] + t.cards[1] == 40);
            CHECK(t.denari[0] + t.denari[1] == 10);
            CHECK(t.settebello[0] != t.settebello[1]);
            totalScope += t.scope[0] + t.scope[1];
        }
        CHECK(hands < 100);
        scopaWins[g.matchWinner()]++;
    }
    printf("Scopa: 2000 partite ok (vittorie %d/%d, scope totali %d)\n", scopaWins[0], scopaWins[1], totalScope);

    int bw[3] = {0, 0, 0};
    for (int seed = 1; seed <= 5000; seed++) {
        gRng.seed(seed * 104729);
        Briscola b; b.newGame(seed & 1);
        int tricks = 0;
        while (!b.over()) {
            while (!b.trickReady()) {
                int p = b.toPlay(), hi;
                b.aiChoose(p, hi, gRng);
                CHECK(hi >= 0 && hi < b.hand[p].n);
                b.play(p, hi);
            }
            int w = b.resolveTrick(); tricks++;
            Card d[2]; b.drawAfterTrick(w, d);
        }
        CHECK(tricks == 20);
        CHECK(b.points[0] + b.points[1] == 120);
        bw[b.points[0] > 60 ? 0 : b.points[0] == 60 ? 2 : 1]++;
    }
    printf("Briscola: 5000 partite ok (G0 %d, G1 %d, pari %d)\n", bw[0], bw[1], bw[2]);
    return 0;
}
