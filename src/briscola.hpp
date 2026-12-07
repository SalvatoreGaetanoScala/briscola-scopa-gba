// Regole della Briscola (2 giocatori) + IA.
#pragma once
#include "cards.hpp"

struct Briscola {
    Deck deck;
    Card briscola = NO_CARD;     // carta scoperta sotto il mazzo
    int trump = 0;               // seme di briscola
    CardList<3> hand[2];
    int points[2] = {0, 0};
    u8 tricks[2] = {0, 0};
    int leader = 0;              // chi apre la mano corrente
    Card played[2] = {NO_CARD, NO_CARD};
    int firstLeader = 0;

    void newGame(int starter);
    bool trickReady() const { return played[0] != NO_CARD && played[1] != NO_CARD; }
    int toPlay() const { return played[leader] == NO_CARD ? leader : leader ^ 1; }
    void play(int p, int handIdx) { played[p] = hand[p].removeAt(handIdx); }
    int resolveTrick();          // ritorna il vincitore, assegna punti
    void drawAfterTrick(int winner, Card* drawn);   // drawn[p] = carta pescata o NO_CARD
    bool over() const { return hand[0].empty() && hand[1].empty() && deck.left() == 0; }
    bool deckHasCards() const { return deck.left() > 0; }

    int beats(Card lead, Card follow) const;    // 0 = vince lead, 1 = vince follow
    void aiChoose(int p, int& handIdx, Rng& rng) const;
};

int briscolaPoints(Card c);
int briscolaStrength(Card c);
