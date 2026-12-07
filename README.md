# Carte Siciliane – Scopa & Briscola (GBA)

Gioco di carte siciliane per Game Boy Advance, scritto in C++17 con devkitARM.
Due modalità contro la CPU: **Scopa** (partita a 11 punti) e **Briscola** (vince chi supera 60).

![titolo](assets/screenshots/title.png) ![scopa](assets/screenshots/scopa.png)
![fine smazzata](assets/screenshots/fine.png) ![briscola](assets/screenshots/briscola.png)

Il mazzo completo da 40 carte (anteprima in `assets/preview/mazzo_siciliano.png`):

![mazzo](assets/preview/mazzo_siciliano.png)

---

## 1. Installare devkitPro sul Mac (Apple Silicon M1–M4)

```bash
xcode-select --install                       # strumenti da riga di comando di Apple
```

1. Scarica `devkitpro-pacman-installer.pkg` da <https://github.com/devkitPro/pacman/releases/latest>
   e installalo (tasto destro → Apri, se macOS lo blocca).
2. Installa la toolchain GBA:

```bash
sudo dkp-pacman -Sy
sudo dkp-pacman -S gba-dev                   # Invio per accettare tutto il gruppo
```

3. Aggiungi le variabili d'ambiente a `~/.zshrc`, poi apri un nuovo terminale:

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH=$DEVKITPRO/tools/bin:$PATH
```

4. Emulatore consigliato: **mGBA** (`brew install --cask mgba`, oppure da mgba.io).

## 2. Compilare e giocare

```bash
cd "balatro (carte siciliane edition)"
make            # -> carte_siciliane.gba
make run        # apre la ROM in mGBA
make test       # simula migliaia di partite IA vs IA e verifica le regole
make assets     # rigenera la grafica (serve python3; Pillow opzionale per le anteprime)
make clean
```

Nella cartella c'è già una `carte_siciliane.gba` compilata e con header corretto (gbafix),
quindi puoi provarla subito in mGBA o su una flash cart.

### Comandi

| Tasto | Azione |
|---|---|
| ◀ ▶ | scegli la carta in mano |
| A | gioca la carta / conferma la presa |
| ◀ ▶ (in scelta presa) | passa tra le prese possibili (carte evidenziate in giallo) |
| B | annulla la scelta della presa |
| SELECT | torna al menu (con conferma) |

## 3. Architettura

```
src/
  hw.hpp            registri GBA, DMA, tasti (nessuna dipendenza da libgba/libtonc)
  sys.cpp           IRQ VBlank (handler ARM in IWRAM) + VBlankIntrWait del BIOS
  video.hpp/.cpp    motore tile: mappe ombra in IWRAM, sprite, testo, pannelli
  core.hpp/.cpp     input con autorepeat, RNG xorshift, effetti sonori PSG, tween
  cards.hpp         carta = 1 byte (seme*10 + valore-1), mazzo, liste a capacità fissa
  scopa.*           regole Scopa, conteggio punti, IA        (logica pura, testabile su PC)
  briscola.*        regole Briscola, IA                      (logica pura, testabile su PC)
  scene.hpp         interfaccia Scene, layout, animazione carte in volo
  main.cpp          loop principale, menu titolo, regole
  scopa_scene.cpp   UI/stati della partita a Scopa
  briscola_scene.cpp UI/stati della partita a Briscola
  gfx/assets.*      GENERATO da tools/gen_assets.py
tools/gen_assets.py disegna carte, dorso, font, tavolo e cursore -> tile 4bpp + palette
tests/logic_test.cpp test delle regole su PC
```

**Scelte per l'efficienza**

- **Mode 0 a tile.** Tutte le 42 grafiche carta (40 carte + dorso + slot) occupano 1008 tile 4bpp
  (31,5 KB) e sono caricate **una sola volta** nei charblock 0-1 della VRAM. Disegnare una carta
  significa scrivere 24 voci di tilemap: nessuna copia di pixel durante il gioco.
- **Evidenziazione gratuita.** Le carte selezionabili usano un altro banco palette
  (fondo giallo / bordo arancio) cambiando solo 4 bit nella voce di mappa.
- **Mappe ombra + DMA in VBlank.** Le tre mappe (testo, carte, tavolo) vivono in IWRAM; vengono
  trasferite con DMA3 solo se modificate e solo durante il VBlank → niente tearing, CPU quasi sempre
  in `VBlankIntrWait` (basso consumo).
- **Sprite solo per le carte in movimento.** Una carta in volo = 2 OBJ (32×32 + 32×16) che condividono
  il layout di tile della carta: basta copiare 768 byte in VRAM OBJ.
- **Zero heap, zero eccezioni, zero RTTI.** Strutture a capacità fissa, ROM di ~64 KB.
- **Logica separata dall'hardware**: `scopa.cpp` e `briscola.cpp` compilano anche su PC; `make test`
  gioca 2000 partite di Scopa e 5000 di Briscola verificando le invarianti (40 carte, 120 punti, ecc.).

**Livelli grafici**

| Layer | Contenuto | Priorità | charblock / screenblock |
|---|---|---|---|
| BG0 | testo e HUD | 0 | 2 / 28 |
| BG1 | carte | 1 | 0-1 / 29 |
| BG2 | panno verde e pannelli | 3 | 2 / 30 |
| OBJ | carte in volo (prio 1), freccia cursore (prio 0) | – | 1D mapping |

## 4. Regole implementate

**Scopa** – 4 carte in tavola (si rimischia con 3+ re), 3 a testa, si ridistribuisce a mani vuote.
Presa per valore uguale (obbligatoria se esiste) o per somma. Scopa = tavolo svuotato (non vale
all'ultima giocata). Le carte rimaste vanno a chi ha preso per ultimo. Punti: carte (>20),
denari (>5), settebello, primiera (7=21, 6=18, A=16, 5=15, 4=14, 3=13, 2=12, figure=10;
serve un seme per tipo), scope. Partita a 11.

**Briscola** – 3 carte a testa, la carta sotto il mazzo indica la briscola e viene pescata per ultima.
Non c'è obbligo di rispondere al seme. A=11, 3=10, R=4, C=3, F=2. Vince chi fa più di 60.

**IA** – Scopa: valuta ogni giocata (carte, denari, settebello, primiera, scope) e penalizza i tavoli
che lasciano una scopa all'avversario, contando le carte già uscite. Briscola: apre con lisci,
risponde prendendo i carichi con la carta meno costosa e non spreca briscole sui lisci.

## 5. Personalizzare la grafica

Le carte sono disegnate in codice in `tools/gen_assets.py` (pips 7×8, assi grandi, figure Fante/Cavallo/Re,
indici colorati per seme: Denari oro, Coppe rosso, Spade blu, Bastoni verde). Modifica lo script e lancia
`make assets && make`. Le anteprime finiscono in `assets/preview/`.
