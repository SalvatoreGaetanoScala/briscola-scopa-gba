#include "scopa.hpp"

int primieraValue(int rank) {
    static const u8 v[11] = {0, 16, 12, 13, 14, 15, 18, 21, 10, 10, 10};
    return v[rank];
}

void Scopa::newMatch() {
    score[0] = score[1] = 0;
    dealer = 1;
}

void Scopa::newHand() {
    dealer ^= 1;
    for (;;) {
        deck.shuffle(gRng);
        table.clear();
        for (int i = 0; i < 4; i++) table.push(deck.draw());
        int re = 0;
        for (int i = 0; i < 4; i++) re += rankOf(table[i]) == 10;
        if (re < 3) break;              // con 3+ re in tavola si rimischia
    }
    for (int p = 0; p < 2; p++) { hand[p].clear(); taken[p].clear(); scope[p] = 0; }
    lastTaker = -1;
    dealHands();
    turn = dealer ^ 1;                  // inizia chi non ha dato le carte
}

void Scopa::dealHands() {
    for (int i = 0; i < 3; i++)
        for (int p = 0; p < 2; p++) {
            int q = (dealer + 1 + p) & 1;
            hand[q].push(deck.draw());
        }
}

namespace {
struct CapSearch {
    const CardList<40>* t;
    u32* out; int max; int count;
    void dfs(int start, int remaining, u32 mask, int depth) {
        if (count >= max) return;
        if (remaining == 0) { if (depth >= 2) out[count++] = mask; return; }
        for (int i = start; i < t->n && i < 32; i++) {
            int r = rankOf((*t)[i]);
            if (r <= remaining) dfs(i + 1, remaining - r, mask | (1u << i), depth + 1);
        }
    }
};
}  // namespace

int Scopa::captures(Card c, u32* out, int max) const {
    int r = rankOf(c), n = 0;
    // Regola: se c'e' una carta dello stesso valore si e' obbligati a prendere quella
    for (int i = 0; i < table.n && i < 32; i++)
        if (rankOf(table[i]) == r && n < max) out[n++] = 1u << i;
    if (n) return n;
    CapSearch s{&table, out, max, 0};
    s.dfs(0, r, 0, 0);
    return s.count;
}

Scopa::Result Scopa::play(int p, int handIdx, u32 mask) {
    Result res{hand[p].removeAt(handIdx), mask, false};
    if (mask) {
        taken[p].push(res.played);
        for (int i = table.n - 1; i >= 0; i--)
            if (mask & (1u << i)) taken[p].push(table.removeAt(i));
        lastTaker = p;
        bool lastPlay = deck.left() == 0 && hand[0].empty() && hand[1].empty();
        if (table.empty() && !lastPlay) { scope[p]++; res.scopa = true; }
    } else {
        table.push(res.played);
    }
    turn = p ^ 1;
    return res;
}

void Scopa::finishHand(ScopaTally& t) {
    if (lastTaker >= 0)
        while (!table.empty()) taken[lastTaker].push(table.removeAt(table.n - 1));

    int best[2][4] = {};
    bool allSuits[2];
    for (int p = 0; p < 2; p++) {
        t.cards[p] = taken[p].n;
        t.denari[p] = 0; t.settebello[p] = false; t.scope[p] = scope[p];
        for (int i = 0; i < taken[p].n; i++) {
            Card c = taken[p][i];
            if (suitOf(c) == DENARI) t.denari[p]++;
            if (c == SETTEBELLO) t.settebello[p] = true;
            int v = primieraValue(rankOf(c));
            if (v > best[p][suitOf(c)]) best[p][suitOf(c)] = v;
        }
        int sum = 0; allSuits[p] = true;
        for (int s = 0; s < 4; s++) { sum += best[p][s]; if (!best[p][s]) allSuits[p] = false; }
        t.primiera[p] = (u8)sum;
    }
    auto award = [](int a, int b, u8* out) { out[0] = a > b; out[1] = b > a; };
    award(t.cards[0], t.cards[1], t.pCards);
    award(t.denari[0], t.denari[1], t.pDenari);
    t.pSette[0] = t.settebello[0]; t.pSette[1] = t.settebello[1];
    if (allSuits[0] != allSuits[1]) { t.pPrim[0] = allSuits[0]; t.pPrim[1] = allSuits[1]; }
    else if (allSuits[0]) award(t.primiera[0], t.primiera[1], t.pPrim);
    else { t.pPrim[0] = t.pPrim[1] = 0; }
    for (int p = 0; p < 2; p++) {
        t.total[p] = (u8)(t.pCards[p] + t.pDenari[p] + t.pSette[p] + t.pPrim[p] + t.scope[p]);
        score[p] += t.total[p];
    }
}

int Scopa::matchWinner() const {
    if ((score[0] >= TARGET || score[1] >= TARGET) && score[0] != score[1])
        return score[0] > score[1] ? 0 : 1;
    return -1;
}

// ---------------------------------------------------------------- IA ----------
int Scopa::evalMove(int p, int hi, u32 mask) const {
    Card c = hand[p][hi];
    int s = 0;
    int remSum = 0, remN = 0;
    auto value = [](Card x) {
        int v = 0;
        if (suitOf(x) == DENARI) v += 12;
        if (x == SETTEBELLO) v += 90;
        int r = rankOf(x);
        if (r == 7) v += 22; else if (r == 6) v += 9; else if (r == 1) v += 6;
        return v;
    };
    if (mask) {
        s += 10 + value(c);
        for (int i = 0; i < table.n; i++) {
            if (mask & (1u << i)) { s += 10 + value(table[i]); }
            else { remSum += rankOf(table[i]); remN++; }
        }
        bool lastPlay = deck.left() == 0 && hand[0].n + hand[1].n == 1;
        if (remN == 0 && !lastPlay) s += 400;              // SCOPA!
    } else {
        s -= value(c) + 4;
        s += rankOf(c);                                     // meglio calare carte alte
        for (int i = 0; i < table.n; i++) { remSum += rankOf(table[i]); remN++; }
        remSum += rankOf(c); remN++;
    }
    // Rischio scopa per l'avversario: carte non ancora viste del valore "remSum"
    if (remN > 0 && remSum <= 10) {
        int seen = 0;
        auto count = [&](Card x) { if (rankOf(x) == remSum) seen++; };
        for (int q = 0; q < 2; q++) for (int i = 0; i < taken[q].n; i++) count(taken[q][i]);
        for (int i = 0; i < table.n; i++) count(table[i]);
        for (int i = 0; i < hand[p].n; i++) count(hand[p][i]);
        if (!mask) count(c);
        int unseen = 4 - seen;
        if (unseen > 0) s -= 60 + 25 * unseen;
    }
    return s;
}

void Scopa::aiChoose(int p, int& handIdx, u32& mask, Rng& rng) const {
    int bestS = -100000;
    handIdx = 0; mask = 0;
    for (int h = 0; h < hand[p].n; h++) {
        u32 opts[MAX_OPTS];
        int n = captures(hand[p][h], opts);
        if (n == 0) {
            int s = evalMove(p, h, 0) + rng.range(6);
            if (s > bestS) { bestS = s; handIdx = h; mask = 0; }
        }
        for (int o = 0; o < n; o++) {
            int s = evalMove(p, h, opts[o]) + rng.range(6);
            if (s > bestS) { bestS = s; handIdx = h; mask = opts[o]; }
        }
    }
}
