#!/usr/bin/env python3
"""
Generatore di asset per "Carte Siciliane" (GBA).

Disegna proceduralmente le 40 carte siciliane (Denari, Coppe, Spade, Bastoni),
il dorso, lo slot vuoto, il font 8x8, le tile del tavolo e il cursore, e li
converte direttamente nel formato nativo del GBA (tile 4bpp, palette BGR555).

Output:
  src/gfx/assets.cpp   dati pronti per la ROM (nessun grit necessario)
  assets/preview/*.png anteprime ingrandite (richiede Pillow, opzionale)

Uso:  python3 tools/gen_assets.py
"""
import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# --------------------------------------------------------------------------
# Palette carte (16 colori, indice 0 = trasparente)
# --------------------------------------------------------------------------
CARD_PAL = [
    (20, 100, 50),    # 0  trasparente (backdrop = panno verde)
    (250, 246, 230),  # 1  crema (fondo carta)
    (24, 20, 28),     # 2  nero (contorno)
    (214, 38, 38),    # 3  rosso
    (120, 16, 24),    # 4  rosso scuro
    (250, 210, 50),   # 5  giallo oro
    (190, 120, 20),   # 6  oro scuro
    (60, 100, 220),   # 7  blu
    (24, 40, 120),    # 8  blu scuro
    (60, 170, 70),    # 9  verde
    (20, 96, 40),     # 10 verde scuro
    (160, 100, 50),   # 11 marrone
    (90, 52, 24),     # 12 marrone scuro
    (250, 196, 156),  # 13 pelle
    (180, 180, 190),  # 14 grigio chiaro
    (170, 220, 250),  # 15 azzurro (lama)
]
# Banco 1: carta evidenziata (fondo giallino, bordo arancio)
HILITE_PAL = list(CARD_PAL)
HILITE_PAL[1] = (255, 236, 130)
HILITE_PAL[2] = (230, 90, 0)
# Banco 2: carta "spenta"
DIM_PAL = [(int(r * .55), int(g * .55), int(b * .55)) for (r, g, b) in CARD_PAL]

FELT_PAL = [
    (0, 0, 0), (28, 112, 60), (22, 96, 52), (38, 128, 72),
    (14, 40, 28), (210, 170, 70), (110, 84, 30), (8, 24, 16),
] + [(0, 0, 0)] * 8

def font_pal(col):
    p = [(0, 0, 0)] * 16
    p[1] = col
    p[2] = (10, 16, 12)
    return p

FONT_WHITE = font_pal((248, 248, 248))
FONT_YELLOW = font_pal((255, 220, 60))
FONT_RED = font_pal((255, 110, 80))
FONT_GRAY = font_pal((150, 170, 160))

CURSOR_PAL = [(0, 0, 0), (255, 230, 40), (16, 16, 16), (240, 130, 0)] + [(0, 0, 0)] * 12

# --------------------------------------------------------------------------
CHARS = {'.': None, 'k': 2, 'w': 1, 'r': 3, 'R': 4, 'y': 5, 'o': 6, 'b': 7, 'B': 8,
         'g': 9, 'G': 10, 'n': 11, 'N': 12, 's': 13, 'l': 14, 'c': 15}


class Canvas:
    def __init__(self, w, h, fill=0):
        self.w, self.h = w, h
        self.p = [[fill] * w for _ in range(h)]

    def px(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h and c is not None:
            self.p[y][x] = c

    def get(self, x, y):
        return self.p[y][x] if 0 <= x < self.w and 0 <= y < self.h else 0

    def rect(self, x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.px(xx, yy, c)

    def ellipse(self, cx, cy, rx, ry, c):
        for yy in range(int(cy - ry - 1), int(cy + ry + 2)):
            for xx in range(int(cx - rx - 1), int(cx + rx + 2)):
                dx = (xx - cx) / (rx + 0.5)
                dy = (yy - cy) / (ry + 0.5)
                if dx * dx + dy * dy <= 1.0:
                    self.px(xx, yy, c)

    def line(self, x0, y0, x1, y1, c):
        dx, dy = abs(x1 - x0), -abs(y1 - y0)
        sx, sy = (1 if x0 < x1 else -1), (1 if y0 < y1 else -1)
        err = dx + dy
        while True:
            self.px(x0, y0, c)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy; x0 += sx
            if e2 <= dx:
                err += dx; y0 += sy

    def stamp(self, x, y, rows, rot180=False):
        if rot180:
            rows = [r[::-1] for r in rows[::-1]]
        for j, row in enumerate(rows):
            for i, ch in enumerate(row):
                self.px(x + i, y + j, CHARS[ch])

    def outline(self, color, inside_of):
        """Contorna (color) i pixel trasparenti adiacenti ai colori 'inside_of'."""
        add = []
        for y in range(self.h):
            for x in range(self.w):
                if self.p[y][x] in (0, 1):
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        if self.get(x + dx, y + dy) in inside_of:
                            add.append((x, y)); break
        for x, y in add:
            self.p[y][x] = color


# --------------------------------------------------------------------------
# Pips piccoli (7x8) e icone indice (5x5)
# --------------------------------------------------------------------------
PIP = {
    0: [".ooooo.",  # Denari: moneta d'oro
        "oyyyyyo",
        "oyyryyo",
        "oyrrryo",
        "oyyryyo",
        "oyyyyyo",
        ".ooooo.",
        "......."],
    1: ["oyyyyyo",  # Coppe: calice
        "orrrrro",
        ".rrwrr.",
        ".oRRRo.",
        "..oyo..",
        "...y...",
        "..yyy..",
        ".ooooo."],
    2: ["...y...",  # Spade: spada
        "...N...",
        ".yyyyy.",
        "..bcB..",
        "..bcB..",
        "..bcB..",
        "..bcB..",
        "...B..."],
    3: ["....NNN",  # Bastoni: randello (diagonale)
        "...NnnN",
        "...NnnN",
        "..NnNG.",
        ".gNnN..",
        ".NnNg..",
        "NnN....",
        ".N....."],
}
MINI = {
    0: [".ooo.", "oyyyo", "oyryo", "oyyyo", ".ooo."],
    1: ["yyyyy", "rrrrr", ".rrr.", "..y..", ".yyy."],
    2: ["..N..", "yyyyy", ".bcB.", ".bcB.", "..B.."],
    3: [".NNN.", ".NnN.", "gNnNg", ".NnN.", "..N.."],
}
DIGITS = {
    1: [".#.", "##.", ".#.", ".#.", "###"],
    2: ["##.", "..#", ".#.", "#..", "###"],
    3: ["##.", "..#", ".#.", "..#", "##."],
    4: ["#.#", "#.#", "###", "..#", "..#"],
    5: ["###", "#..", "##.", "..#", "##."],
    6: [".##", "#..", "###", "#.#", "###"],
    7: ["###", "..#", ".#.", ".#.", ".#."],
    8: ["###", "#..", "##.", "#..", "#.."],   # F (Fante)
    9: [".##", "#..", "#..", "#..", ".##"],   # C (Cavallo)
    10: ["##.", "#.#", "##.", "#.#", "#.#"],  # R (Re)
}
SUIT_INK = {0: 6, 1: 3, 2: 8, 3: 10}             # colore dell'indice
ROBE = {0: (5, 6), 1: (3, 4), 2: (7, 8), 3: (9, 10)}  # vesti delle figure


def glyph_rows(g, color):
    ch = [k for k, v in CHARS.items() if v == color][0]
    return [r.replace('#', ch) for r in g]


# --------------------------------------------------------------------------
# Assi: emblemi grandi
# --------------------------------------------------------------------------
def ace_denari(c, cx, cy):
    c.ellipse(cx, cy, 9, 9, 6)
    c.ellipse(cx, cy, 8, 8, 5)
    c.ellipse(cx, cy, 5, 5, 3)
    c.ellipse(cx, cy, 4, 4, 5)
    c.ellipse(cx, cy, 1.5, 1.5, 4)
    import math
    for i in range(8):
        a = i * math.pi / 4
        c.px(int(round(cx + 6.6 * math.cos(a))), int(round(cy + 6.6 * math.sin(a))), 6)
    for i in range(4):
        a = i * math.pi / 2 + math.pi / 4
        c.px(int(round(cx + 2.8 * math.cos(a))), int(round(cy + 2.8 * math.sin(a))), 3)


def ace_coppe(c, cx, cy):
    top = cy - 10
    c.ellipse(cx, top + 1, 7, 2, 6)            # bordo
    c.ellipse(cx, top + 1, 6, 1, 5)
    for y in range(top + 3, top + 11):         # coppa
        half = 7 - (y - (top + 3)) * 0.55
        for x in range(int(cx - half), int(cx + half + 1)):
            c.px(x, y, 3)
        c.px(int(cx - half) - 1, y, 4)
        c.px(int(cx + half) + 1, y, 4)
    c.rect(cx - 5, top + 5, 11, 1, 5)          # fascia dorata
    c.px(cx - 3, top + 7, 5); c.px(cx, top + 7, 5); c.px(cx + 3, top + 7, 5)
    c.rect(cx - 1, top + 11, 3, 1, 6)
    c.rect(cx, top + 12, 1, 3, 5)
    c.ellipse(cx, top + 14, 2, 1, 6)           # nodo
    c.rect(cx, top + 15, 1, 2, 5)
    c.ellipse(cx, top + 18, 5, 1.2, 6)         # base
    c.rect(cx - 4, top + 18, 9, 1, 5)


def ace_spade(c, cx, cy):
    top = cy - 11
    c.ellipse(cx, top + 1, 1.5, 1.5, 5)        # pomo
    c.rect(cx - 1, top + 3, 3, 4, 12)          # impugnatura
    c.px(cx, top + 4, 11); c.px(cx, top + 6, 11)
    c.rect(cx - 6, top + 7, 13, 2, 6)          # guardia
    c.rect(cx - 5, top + 7, 11, 1, 5)
    c.px(cx - 6, top + 6, 5); c.px(cx + 6, top + 6, 5)
    for y in range(top + 9, top + 21):          # lama
        w = 2 if y < top + 18 else (1 if y < top + 20 else 0)
        c.rect(cx - w, y, 2 * w + 1, 1, 7)
        c.px(cx - w - 1, y, 8); c.px(cx + w + 1, y, 8)
        if w:
            c.px(cx - 1 if w > 1 else cx, y, 15)
    c.px(cx, top + 21, 8)


def ace_bastoni(c, cx, cy):
    top = cy - 11
    for y in range(top, top + 22):             # tronco rastremato
        half = 3.6 - (y - top) * 0.11
        x0, x1 = int(round(cx - half)), int(round(cx + half))
        c.rect(x0, y, x1 - x0 + 1, 1, 11)
        c.px(x0 - 1, y, 12); c.px(x1 + 1, y, 12)
        c.px(x0 + 1, y, 12 if (y - top) % 5 == 0 else 11)
    c.rect(cx - 3, top - 1, 7, 1, 12)
    for (kx, ky) in ((cx - 1, top + 4), (cx + 1, top + 10), (cx - 1, top + 16)):
        c.px(kx, ky, 12); c.px(kx + 1, ky, 12)
    for (lx, ly, d) in ((cx - 5, top + 5, -1), (cx + 5, top + 9, 1), (cx - 5, top + 14, -1)):
        c.px(lx, ly, 9); c.px(lx + d, ly - 1, 9); c.px(lx, ly - 1, 10); c.px(lx + d, ly, 10)
        c.px(lx + 2 * d, ly - 2, 9)


ACES = {0: ace_denari, 1: ace_coppe, 2: ace_spade, 3: ace_bastoni}

# --------------------------------------------------------------------------
# Figure: Fante, Cavallo, Re
# --------------------------------------------------------------------------
def head(c, cx, y, beard=False):
    c.ellipse(cx, y + 3, 3, 3.2, 2)
    c.ellipse(cx, y + 3, 2, 2.3, 13)
    c.px(cx - 1, y + 3, 2); c.px(cx + 1, y + 3, 2)
    if beard:
        c.rect(cx - 2, y + 5, 5, 2, 14)
        c.px(cx - 1, y + 7, 14); c.px(cx, y + 7, 14); c.px(cx + 1, y + 7, 14)
        c.px(cx, y + 5, 4)
    else:
        c.px(cx, y + 5, 4)


def robe(c, x0, y0, x1, y1, suit, flare=0.0):
    lo, hi = ROBE[suit]
    for y in range(y0, y1 + 1):
        ext = int((y - y0) * flare)
        c.rect(x0 - ext, y, x1 - x0 + 1 + 2 * ext, 1, lo)
        c.px(x0 - ext - 1, y, 2); c.px(x1 + ext + 1, y, 2)
        c.px(x0 - ext, y, hi)
    c.rect(x0, y0 - 1, x1 - x0 + 1, 1, 2)


def fante(c, suit):
    cx = 15
    lo, hi = ROBE[suit]
    head(c, cx, 7)
    c.rect(cx - 3, 5, 7, 2, hi); c.rect(cx - 2, 4, 5, 1, lo); c.px(cx + 3, 4, 3)  # berretto
    c.rect(cx - 3, 6, 7, 1, 2)
    robe(c, cx - 3, 15, cx + 3, 28, suit, 0.15)
    c.rect(cx - 3, 22, 7, 1, 2)                 # cintura
    c.px(cx, 22, 5)
    c.rect(cx - 2, 31, 2, 8, 12); c.rect(cx + 1, 31, 2, 8, 12)   # gambe
    c.rect(cx - 3, 39, 3, 2, 2); c.rect(cx + 1, 39, 3, 2, 2)     # scarpe
    c.rect(cx + 4, 17, 2, 5, 13)                # braccio
    c.stamp(cx + 3, 21, PIP[suit])              # tiene il seme
    c.rect(cx - 5, 17, 2, 8, lo); c.rect(cx - 5, 25, 2, 1, 13)


def cavallo(c, suit):
    lo, hi = ROBE[suit]
    # cavallo
    c.ellipse(15, 31, 7, 4, 12)
    c.ellipse(15, 31, 6, 3, 11)
    for lx in (10, 13, 18, 20):
        c.rect(lx, 34, 2, 7, 12); c.rect(lx, 41, 2, 1, 2)
    for i in range(8):                                       # collo inclinato
        c.rect(8 + i // 3, 21 + i, 4, 1, 12); c.rect(9 + i // 3, 21 + i, 2, 1, 11)
    c.ellipse(7, 19, 3, 2, 12); c.ellipse(7, 19, 2, 1, 11)  # testa
    c.px(3, 20, 12); c.px(4, 20, 11); c.px(4, 21, 12); c.px(6, 18, 2)
    c.px(8, 16, 12); c.px(9, 16, 12)                         # orecchie
    for i in range(8):
        c.px(12 + i // 3, 20 + i, 2)                         # criniera
    c.rect(22, 30, 2, 1, 12); c.rect(23, 31, 1, 5, 12)       # coda
    c.rect(13, 28, 6, 2, hi)                                 # gualdrappa
    # cavaliere
    head(c, 16, 7)
    c.rect(13, 6, 7, 2, 14); c.rect(14, 5, 5, 1, 14); c.rect(16, 3, 1, 2, 3)  # elmo+pennacchio
    robe(c, 14, 15, 18, 24, suit)
    c.rect(19, 16, 2, 4, 13)
    c.stamp(19, 12, PIP[suit])
    c.rect(14, 25, 2, 5, 12)


def re(c, suit):
    cx = 15
    lo, hi = ROBE[suit]
    head(c, cx, 8, beard=True)
    c.rect(cx - 3, 6, 7, 2, 5)                   # corona
    for dx in (-3, 0, 3):
        c.px(cx + dx, 5, 5); c.px(cx + dx, 4, 5)
    c.px(cx, 6, 3); c.px(cx - 2, 7, 6); c.px(cx + 2, 7, 6)
    robe(c, cx - 4, 18, cx + 4, 40, suit, 0.12)
    c.rect(cx - 1, 18, 3, 23, 1)                 # ermellino
    for y in (20, 24, 28, 32, 36):
        c.px(cx, y, 2)
    c.rect(cx - 6, 40, 13, 2, 2)
    c.rect(cx - 7, 20, 2, 7, lo); c.rect(cx - 7, 27, 2, 2, 13)   # braccio sx
    c.stamp(cx - 9, 28, PIP[suit])              # seme in mano
    c.rect(cx + 6, 20, 2, 7, lo); c.rect(cx + 6, 27, 2, 2, 13)   # braccio dx
    c.rect(cx + 8, 14, 1, 16, 6); c.ellipse(cx + 8, 13, 1.2, 1.2, 5)  # scettro


FIGURES = {8: fante, 9: cavallo, 10: re}

# --------------------------------------------------------------------------
# Composizione della carta 32x48
# --------------------------------------------------------------------------
W, H = 32, 48
COLS = [8, 17]
CX = 12


def pip_positions(n):
    r3 = [6, 20, 34]
    r4 = [5, 15, 25, 35]
    if n == 2:
        return [(CX, 10), (CX, 30)]
    if n == 3:
        return [(CX, y) for y in r3]
    if n == 4:
        return [(x, y) for y in (10, 30) for x in COLS]
    if n == 5:
        return [(x, y) for y in (6, 34) for x in COLS] + [(CX, 20)]
    if n == 6:
        return [(x, y) for y in r3 for x in COLS]
    if n == 7:
        return [(x, y) for y in (r4[0], r4[2], r4[3]) for x in COLS] + [(CX, r4[1])]
    return []


def card_frame(c, fill=1):
    c.rect(0, 0, W, H, 2)
    c.rect(1, 1, W - 2, H - 2, fill)
    for (x, y) in ((0, 0), (W - 1, 0), (0, H - 1), (W - 1, H - 1)):
        c.px(x, y, 0)
    for (x, y) in ((1, 1), (W - 2, 1), (1, H - 2), (W - 2, H - 2)):
        c.px(x, y, 2)


def make_card(suit, rank):
    c = Canvas(W, H)
    card_frame(c)
    if rank == 1:
        ACES[suit](c, 15, 23)
    elif rank <= 7:
        for (x, y) in pip_positions(rank):
            c.stamp(x, y, PIP[suit])
    else:
        lo, hi = ROBE[suit]
        c.rect(6, 2, 20, 44, 1)
        FIGURES[rank](c, suit)
    ink = SUIT_INK[suit]
    d = glyph_rows(DIGITS[rank], ink)
    c.stamp(2, 2, d)
    c.stamp(1, 8, MINI[suit])
    c.stamp(27, 41, d, rot180=True)
    c.stamp(26, 35, MINI[suit], rot180=True)
    return c


def make_back():
    c = Canvas(W, H)
    card_frame(c, 8)
    c.rect(2, 2, W - 4, H - 4, 3)
    c.rect(3, 3, W - 6, H - 6, 8)
    for y in range(4, H - 4):
        for x in range(4, W - 4):
            if (x + y) % 6 == 0 or (x - y) % 6 == 0:
                c.px(x, y, 7)
            if (x + y) % 6 == 3 and (x - y) % 6 == 3:
                c.px(x, y, 5)
    c.ellipse(15.5, 23.5, 6, 6, 2)
    c.ellipse(15.5, 23.5, 5, 5, 5)
    c.ellipse(15.5, 23.5, 3, 3, 3)
    c.ellipse(15.5, 23.5, 1.5, 1.5, 5)
    return c


def make_slot():
    c = Canvas(W, H)
    for x in range(2, W - 2):
        if (x // 2) % 2 == 0:
            c.px(x, 0, 14); c.px(x, H - 1, 14)
    for y in range(2, H - 2):
        if (y // 2) % 2 == 0:
            c.px(0, y, 14); c.px(W - 1, y, 14)
    return c


# --------------------------------------------------------------------------
# Font 5x7 (maiuscole, cifre, punteggiatura)
# --------------------------------------------------------------------------
FONT = {
    'A': ".###.|#...#|#...#|#####|#...#|#...#|#...#",
    'B': "####.|#...#|#...#|####.|#...#|#...#|####.",
    'C': ".###.|#...#|#....|#....|#....|#...#|.###.",
    'D': "####.|#...#|#...#|#...#|#...#|#...#|####.",
    'E': "#####|#....|#....|####.|#....|#....|#####",
    'F': "#####|#....|#....|####.|#....|#....|#....",
    'G': ".###.|#...#|#....|#.###|#...#|#...#|.####",
    'H': "#...#|#...#|#...#|#####|#...#|#...#|#...#",
    'I': ".###.|..#..|..#..|..#..|..#..|..#..|.###.",
    'J': "..###|...#.|...#.|...#.|...#.|#..#.|.##..",
    'K': "#...#|#..#.|#.#..|##...|#.#..|#..#.|#...#",
    'L': "#....|#....|#....|#....|#....|#....|#####",
    'M': "#...#|##.##|#.#.#|#.#.#|#...#|#...#|#...#",
    'N': "#...#|#...#|##..#|#.#.#|#..##|#...#|#...#",
    'O': ".###.|#...#|#...#|#...#|#...#|#...#|.###.",
    'P': "####.|#...#|#...#|####.|#....|#....|#....",
    'Q': ".###.|#...#|#...#|#...#|#.#.#|#..#.|.##.#",
    'R': "####.|#...#|#...#|####.|#.#..|#..#.|#...#",
    'S': ".####|#....|#....|.###.|....#|....#|####.",
    'T': "#####|..#..|..#..|..#..|..#..|..#..|..#..",
    'U': "#...#|#...#|#...#|#...#|#...#|#...#|.###.",
    'V': "#...#|#...#|#...#|#...#|#...#|.#.#.|..#..",
    'W': "#...#|#...#|#...#|#.#.#|#.#.#|#.#.#|.#.#.",
    'X': "#...#|#...#|.#.#.|..#..|.#.#.|#...#|#...#",
    'Y': "#...#|#...#|.#.#.|..#..|..#..|..#..|..#..",
    'Z': "#####|....#|...#.|..#..|.#...|#....|#####",
    '0': ".###.|#...#|#..##|#.#.#|##..#|#...#|.###.",
    '1': "..#..|.##..|..#..|..#..|..#..|..#..|.###.",
    '2': ".###.|#...#|....#|...#.|..#..|.#...|#####",
    '3': "####.|....#|....#|.###.|....#|....#|####.",
    '4': "...#.|..##.|.#.#.|#..#.|#####|...#.|...#.",
    '5': "#####|#....|####.|....#|....#|#...#|.###.",
    '6': "..##.|.#...|#....|####.|#...#|#...#|.###.",
    '7': "#####|....#|...#.|..#..|.#...|.#...|.#...",
    '8': ".###.|#...#|#...#|.###.|#...#|#...#|.###.",
    '9': ".###.|#...#|#...#|.####|....#|...#.|.##..",
    '!': "..#..|..#..|..#..|..#..|..#..|.....|..#..",
    '?': ".###.|#...#|....#|...#.|..#..|.....|..#..",
    '.': ".....|.....|.....|.....|.....|.##..|.##..",
    ',': ".....|.....|.....|.....|.##..|..#..|.#...",
    ':': ".....|.##..|.##..|.....|.##..|.##..|.....",
    ';': ".....|.##..|.##..|.....|.##..|..#..|.#...",
    '-': ".....|.....|.....|#####|.....|.....|.....",
    '+': ".....|..#..|..#..|#####|..#..|..#..|.....",
    '=': ".....|.....|#####|.....|#####|.....|.....",
    '/': "....#|....#|...#.|..#..|.#...|#....|#....",
    '(': "...#.|..#..|.#...|.#...|.#...|..#..|...#.",
    ')': ".#...|..#..|...#.|...#.|...#.|..#..|.#...",
    "'": "..#..|..#..|.#...|.....|.....|.....|.....",
    '"': ".#.#.|.#.#.|.....|.....|.....|.....|.....",
    '<': "...#.|..#..|.#...|#....|.#...|..#..|...#.",
    '>': ".#...|..#..|...#.|....#|...#.|..#..|.#...",
    '%': "##..#|##..#|...#.|..#..|.#...|#..##|#..##",
    '*': ".....|#.#.#|.###.|#####|.###.|#.#.#|.....",
    '#': ".#.#.|#####|.#.#.|.#.#.|.#.#.|#####|.#.#.",
    '_': ".....|.....|.....|.....|.....|.....|#####",
}
ARROW_L = "...#.|..##.|.###.|####.|.###.|..##.|...#."
ARROW_R = ".#...|.##..|.###.|.####|.###.|.##..|.#..."


def font_tile(pattern):
    c = Canvas(8, 8)
    if pattern:
        rows = pattern.split('|')
        for y, r in enumerate(rows):
            for x, ch in enumerate(r):
                if ch == '#':
                    c.px(x + 1, y, 1)
                    if c.get(x + 2, y + 1) == 0:
                        c.px(x + 2, y + 1, 2)
        # ridisegna il pieno sopra l'ombra
        for y, r in enumerate(rows):
            for x, ch in enumerate(r):
                if ch == '#':
                    c.px(x + 1, y, 1)
    return c


def suit_font_tile(suit):
    c = Canvas(8, 8)
    big = PIP[suit]
    c.stamp(0, 0, big)
    return c


# --------------------------------------------------------------------------
# Tile del tavolo (palette felt)
# --------------------------------------------------------------------------
def felt_tile(variant):
    import random
    rnd = random.Random(17 + variant)
    c = Canvas(8, 8, 1)
    for _ in range(6):
        c.px(rnd.randrange(8), rnd.randrange(8), 2 if rnd.random() < .6 else 3)
    return c


def panel_tiles():
    """9-slice: TL T TR L C R BL B BR (bordo oro, interno scuro)."""
    tiles = []
    for ty in range(3):
        for tx in range(3):
            c = Canvas(8, 8, 4)
            if ty == 0:
                c.rect(0, 1, 8, 1, 5); c.rect(0, 0, 8, 1, 7); c.rect(0, 2, 8, 1, 6)
            if ty == 2:
                c.rect(0, 6, 8, 1, 5); c.rect(0, 7, 8, 1, 7); c.rect(0, 5, 8, 1, 6)
            if tx == 0:
                c.rect(1, 0, 1, 8, 5); c.rect(0, 0, 1, 8, 7); c.rect(2, 0, 1, 8, 6)
            if tx == 2:
                c.rect(6, 0, 1, 8, 5); c.rect(7, 0, 1, 8, 7); c.rect(5, 0, 1, 8, 6)
            # angoli arrotondati
            if (tx, ty) == (0, 0):
                c.rect(0, 0, 2, 2, 0); c.px(2, 2, 5); c.px(1, 2, 5); c.px(2, 1, 5)
            if (tx, ty) == (2, 0):
                c.rect(6, 0, 2, 2, 0); c.px(5, 2, 5); c.px(6, 2, 5); c.px(5, 1, 5)
            if (tx, ty) == (0, 2):
                c.rect(0, 6, 2, 2, 0); c.px(2, 5, 5); c.px(1, 5, 5); c.px(2, 6, 5)
            if (tx, ty) == (2, 2):
                c.rect(6, 6, 2, 2, 0); c.px(5, 5, 5); c.px(6, 5, 5); c.px(5, 6, 5)
            tiles.append(c)
    return tiles


def cursor_tiles():
    art = [
        "....kkkkkkkk....",
        "....kyyyyyyk....",
        "....kyyyyyyk....",
        "....kyyyyyyk....",
        "....kyyyyyyk....",
        "kkkkkyyyyyykkkkk",
        ".kyyyyyyyyyyyyk.",
        "..kyyyyyyyyyyk..",
        "...kyyyyyyyyk...",
        "....kyyyyyyk....",
        ".....kyyyyk.....",
        "......kyyk......",
        ".......kk.......",
        "................",
        "................",
        "................",
    ]
    m = {'.': 0, 'k': 2, 'y': 1, 'o': 3}
    c = Canvas(16, 16)
    for y, r in enumerate(art):
        for x, ch in enumerate(r):
            c.px(x, y, m[ch])
    # ombra arancio sul lato destro della freccia
    for y in range(16):
        for x in range(15, 0, -1):
            if c.get(x, y) == 1 and c.get(x + 1, y) == 2:
                c.px(x, y, 3); break
    return c


# --------------------------------------------------------------------------
# Conversione in tile 4bpp
# --------------------------------------------------------------------------
def to_tiles(c):
    """Canvas -> lista di tile (8 u32), ordine row-major (compatibile con OBJ 1D)."""
    out = []
    for ty in range(c.h // 8):
        for tx in range(c.w // 8):
            words = []
            for y in range(8):
                v = 0
                for x in range(8):
                    v |= (c.p[ty * 8 + y][tx * 8 + x] & 15) << (4 * x)
                words.append(v)
            out.append(words)
    return out


def bgr555(rgb):
    r, g, b = rgb
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def emit_tiles(f, name, tiles):
    f.write("alignas(4) const u32 %s[%d] = {\n" % (name, len(tiles) * 8))
    for t in tiles:
        f.write("  " + ",".join("0x%08X" % w for w in t) + ",\n")
    f.write("};\n\n")


def emit_pal(f, name, pals):
    f.write("alignas(4) const u16 %s[%d] = {\n" % (name, 16 * len(pals)))
    for p in pals:
        f.write("  " + ",".join("0x%04X" % bgr555(c) for c in p) + ",\n")
    f.write("};\n\n")


def main():
    cards = []
    for suit in range(4):
        for rank in range(1, 11):
            cards.append(make_card(suit, rank))
    cards.append(make_back())
    cards.append(make_slot())
    card_tiles = []
    for c in cards:
        card_tiles += to_tiles(c)
    assert len(card_tiles) == 42 * 24 <= 1024

    ui = []
    for code in range(32, 96):
        ui.append(font_tile(FONT.get(chr(code))))
    for s in range(4):
        ui.append(suit_font_tile(s))                     # 64..67
    ui.append(font_tile(ARROW_L)); ui.append(font_tile(ARROW_R))  # 68,69
    ui.append(felt_tile(0)); ui.append(felt_tile(1))    # 70,71
    ui += panel_tiles()                                  # 72..80
    ui_tiles = []
    for t in ui:
        ui_tiles += to_tiles(t)

    cur = to_tiles(cursor_tiles())

    out_dir = os.path.join(ROOT, "src", "gfx")
    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "assets.cpp"), "w") as f:
        f.write("// GENERATO da tools/gen_assets.py - non modificare a mano\n")
        f.write('#include "assets.hpp"\n\n')
        emit_tiles(f, "kCardTiles", card_tiles)
        emit_tiles(f, "kUiTiles", ui_tiles)
        emit_tiles(f, "kCursorTiles", cur)
        emit_pal(f, "kCardPal", [CARD_PAL, HILITE_PAL, DIM_PAL])
        emit_pal(f, "kUiPal", [FELT_PAL, FONT_WHITE, FONT_YELLOW, FONT_RED, FONT_GRAY])
        emit_pal(f, "kCursorPal", [CURSOR_PAL])
    with open(os.path.join(out_dir, "assets.hpp"), "w") as f:
        f.write("// GENERATO da tools/gen_assets.py - non modificare a mano\n#pragma once\n#include \"../hw.hpp\"\n\n")
        f.write("constexpr int kCardTileCount = %d;\n" % len(card_tiles))
        f.write("constexpr int kUiTileCount = %d;\n" % len(ui))
        f.write("constexpr int kCursorTileCount = %d;\n" % len(cur))
        f.write("extern const u32 kCardTiles[%d];\nextern const u32 kUiTiles[%d];\nextern const u32 kCursorTiles[%d];\n"
                % (len(card_tiles) * 8, len(ui_tiles) * 8, len(cur) * 8))
        f.write("extern const u16 kCardPal[48];\nextern const u16 kUiPal[80];\nextern const u16 kCursorPal[16];\n")
    print("assets.cpp: %d tile carte, %d tile UI" % (len(card_tiles), len(ui)))

    # ---- anteprime PNG ----
    try:
        from PIL import Image
    except ImportError:
        print("Pillow non installato: salto le anteprime PNG")
        return
    prev = os.path.join(ROOT, "assets", "preview")
    os.makedirs(prev, exist_ok=True)
    sheet = Image.new("RGB", (10 * (W + 4) + 4, 4 * (H + 4) + 4 + H + 4), CARD_PAL[0])
    for i, c in enumerate(cards):
        img = Image.new("RGB", (W, H))
        img.putdata([CARD_PAL[v] for row in c.p for v in row])
        if i < 40:
            sx, sy = (i % 10) * (W + 4) + 4, (i // 10) * (H + 4) + 4
        else:
            sx, sy = (i - 40) * (W + 4) + 4, 4 * (H + 4) + 4
        sheet.paste(img, (sx, sy))
    sheet.resize((sheet.width * 3, sheet.height * 3), Image.NEAREST).save(os.path.join(prev, "mazzo_siciliano.png"))
    fimg = Image.new("RGB", (16 * 8, 5 * 8), (20, 60, 40))
    pals = [FONT_WHITE] * 64 + [CARD_PAL] * 4 + [FONT_WHITE] * 2 + [FELT_PAL] * 11
    for i, t in enumerate(ui):
        timg = Image.new("RGB", (8, 8))
        timg.putdata([pals[i][v] if v else (20, 60, 40) for row in t.p for v in row])
        fimg.paste(timg, ((i % 16) * 8, (i // 16) * 8))
    fimg.resize((fimg.width * 4, fimg.height * 4), Image.NEAREST).save(os.path.join(prev, "font_ui.png"))
    print("anteprime in assets/preview/")


if __name__ == "__main__":
    main()
