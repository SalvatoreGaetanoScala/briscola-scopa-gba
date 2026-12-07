// Regole della Scopa (2 giocatori) + IA. Logica pura: nessun accesso all'hardware.
#pragma once
#include "cards.hpp"

struct ScopaTally {
    u8 cards[2], denari[2], primiera[2], scope[2];
    bool settebello[2];
    u8 pCards[2], pDenari[2], pSette[2], pPrim[2];   // punti assegnati per voce
    u8 total[2];
};

struct Scopa {
    static constexpr int TARGET = 11;
    static constexpr int MAX_OPTS = 16;

    Deck deck;
    CardList<40> table;
    CardList<3> hand[2];
    CardList<40> taken[2];
    u8 scope[2] = {0, 0};
    int score[2] = {0, 0};
    int dealer = 1, turn = 0, lastTaker = -1;

    void newMatch();
    void newHand();                  // mischia, 4 in tavola, 3 a testa
    bool needRedeal() const { return hand[0].empty() && hand[1].empty() && deck.left() > 0; }
    void dealHands();
    bool handOver() const { return hand[0].empty() && hand[1].empty() && deck.left() == 0; }

    // Prese possibili per la carta c: maschere di bit sugli indici del tavolo.
    // Restituisce 0 se la carta va calata.
    int captures(Card c, u32* out, int max = MAX_OPTS) const;

    struct Result { Card played; u32 mask; bool scopa; };
    Result play(int p, int handIdx, u32 mask);

    void finishHand(ScopaTally& t);  // ultime carte a chi ha preso per ultimo + punteggio
    int matchWinner() const;         // -1 = si continua

    // IA: sceglie carta e presa
    void aiChoose(int p, int& handIdx, u32& mask, Rng& rng) const;

private:
    int evalMove(int p, int hi, u32 mask) const;
};

int primieraValue(int rank);
