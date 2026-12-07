#include "briscola.hpp"

int briscolaPoints(Card c) {
    static const u8 v[11] = {0, 11, 0, 10, 0, 0, 0, 0, 2, 3, 4};
    return v[rankOf(c)];
}

int briscolaStrength(Card c) {   // A > 3 > R > C > F > 7 > 6 > 5 > 4 > 2
    static const u8 v[11] = {0, 10, 1, 9, 2, 3, 4, 5, 6, 7, 8};
    return v[rankOf(c)];
}

void Briscola::newGame(int starter) {
    deck.shuffle(gRng);
    for (int p = 0; p < 2; p++) { hand[p].clear(); points[p] = 0; tricks[p] = 0; }
    for (int i = 0; i < 3; i++) { hand[starter].push(deck.draw()); hand[starter ^ 1].push(deck.draw()); }
    briscola = deck.last();
    trump = suitOf(briscola);
    leader = firstLeader = starter;
    played[0] = played[1] = NO_CARD;
}

int Briscola::beats(Card lead, Card follow) const {
    if (suitOf(lead) == suitOf(follow))
        return briscolaStrength(follow) > briscolaStrength(lead) ? 1 : 0;
    return suitOf(follow) == trump ? 1 : 0;
}

int Briscola::resolveTrick() {
    int follower = leader ^ 1;
    int w = beats(played[leader], played[follower]) ? follower : leader;
    points[w] += briscolaPoints(played[0]) + briscolaPoints(played[1]);
    tricks[w]++;
    played[0] = played[1] = NO_CARD;
    leader = w;
    return w;
}

void Briscola::drawAfterTrick(int winner, Card* drawn) {
    drawn[0] = drawn[1] = NO_CARD;
    if (deck.left() < 2) return;   // 40 carte, 2 giocatori: il mazzo si esaurisce in pari
    drawn[winner] = deck.draw();
    drawn[winner ^ 1] = deck.draw();
    hand[winner].push(drawn[winner]);
    hand[winner ^ 1].push(drawn[winner ^ 1]);
}

void Briscola::aiChoose(int p, int& handIdx, Rng& rng) const {
    const int opp = p ^ 1;
    const bool lateGame = deck.left() == 0;
    int best = -100000;
    handIdx = 0;
    for (int i = 0; i < hand[p].n; i++) {
        Card m = hand[p][i];
        int pts = briscolaPoints(m);
        bool isTrump = suitOf(m) == trump;
        int s;
        if (played[opp] == NO_CARD) {
            // Apro io: butta un "liscio", conserva carichi e briscole
            s = -pts * 3 - (isTrump ? 12 + briscolaStrength(m) * 2 : 0) - briscolaStrength(m);
            if (lateGame) s = -pts * 2 - briscolaStrength(m);
        } else {
            Card l = played[opp];
            int pot = briscolaPoints(l) + pts;
            bool win = beats(l, m) == 1;
            if (win) {
                int cost = isTrump ? 6 + briscolaStrength(m) + pts : 0;
                s = pot * 4 - cost;
                if (pot == 0 && isTrump) s -= 25;      // non sprecare briscole su lisci
            } else {
                s = -pot * 4 - briscolaStrength(m) - (isTrump ? 15 : 0);
            }
        }
        s += rng.range(3);
        if (s > best) { best = s; handIdx = i; }
    }
}
