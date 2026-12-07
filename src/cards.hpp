// Mazzo siciliano da 40 carte. Una carta e' un byte: id = seme*10 + (valore-1).
// Lo stesso id e' l'indice grafico (0..39), quindi niente tabelle di conversione.
#pragma once
#include "hw.hpp"
#include "core.hpp"

enum Suit : u8 { DENARI = 0, COPPE = 1, SPADE = 2, BASTONI = 3 };
using Card = u8;
constexpr Card NO_CARD = 0xFF;

constexpr int suitOf(Card c) { return c / 10; }
constexpr int rankOf(Card c) { return c % 10 + 1; }      // 1..10 (8=F, 9=C, 10=R)
constexpr Card makeCard(int suit, int rank) { return (Card)(suit * 10 + rank - 1); }
constexpr Card SETTEBELLO = makeCard(DENARI, 7);

// Lista a capacita' fissa (nessuna allocazione dinamica)
template <int N>
struct CardList {
    Card c[N];
    u8 n = 0;
    void clear() { n = 0; }
    void push(Card x) { if (n < N) c[n++] = x; }
    Card operator[](int i) const { return c[i]; }
    Card removeAt(int i) {
        Card x = c[i];
        for (int j = i; j < n - 1; j++) c[j] = c[j + 1];
        n--;
        return x;
    }
    int find(Card x) const { for (int i = 0; i < n; i++) if (c[i] == x) return i; return -1; }
    bool empty() const { return n == 0; }
};

struct Deck {
    Card c[40];
    u8 top = 0;
    void shuffle(Rng& r) {
        for (int i = 0; i < 40; i++) c[i] = (Card)i;
        for (int i = 39; i > 0; i--) { int j = r.range(i + 1); Card t = c[i]; c[i] = c[j]; c[j] = t; }
        top = 0;
    }
    int left() const { return 40 - top; }
    Card draw() { return top < 40 ? c[top++] : NO_CARD; }
    Card last() const { return c[39]; }
};

// Nome breve per i messaggi: es. "7\x01" -> "7" + icona denari
inline void cardLabel(Card c, char* out) {
    static const char kR[] = "1234567FCR";
    out[0] = kR[rankOf(c) - 1];
    out[1] = (char)(1 + suitOf(c));
    out[2] = 0;
}
