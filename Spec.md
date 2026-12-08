# Spec: Simpelt skakprogram med egen evaluate og bestMove

Dec 8, 2026 · @Mark

## Formål og omfang

Programmet er et komplet, regelkorrekt skakspil med grafisk bræt, hvor kun to funktioner er tomme: `evaluate()` og `bestMove()`. Alt andet virker fra start, så disse to kan implementeres og testes uden at røre resten af koden.

Med i første version:

- Alle skakregler: alle brikkers træk, rokade, en passant, bondeforvandling, skak, skakmat, pat og remisregler
- `legalMoves()` der returnerer alle lovlige træk i en stilling; GUI'en tillader kun træk fra denne liste
- To modes: 1v1 (skiftes ved samme skærm) og 1 v AI (AI'en spiller det træk `bestMove()` returnerer)
- Eval bar til venstre for brættet, som viser `evaluate()` efter hvert træk
- Fortryd træk og genstart
- Perft-test der verificerer at træk-generatoren er korrekt

Ikke med (bevidst udeladt for at holde koden lille): ur/tidskontrol, PGN, lyd, drag-and-drop, vending af brættet, tråde, åbningsbog, netværksspil.

Kodestil: så simpel og læsbar som muligt. Ingen bitboards, ingen templates, ingen arv. Navne på engelsk, kommentarer på dansk. Hellere en ekstra linje kode end et smart trick.

## Teknologivalg

Sproget er C++17 med raylib 5.5 til grafik og CMake til build. C++ er valgt frem for Python, fordi en søgefunktion i `bestMove()` (fx minimax) kører 50–100 gange hurtigere i C++, så du kan søge flere træk dybt. Skaklogikken bliver ikke mere læsbar i Python.

raylib er valgt frem for SFML og Qt, fordi det er det mindste API at lære: et vindue, en loop og funktioner som `DrawRectangle`, `DrawCircle`, `DrawText` og `IsMouseButtonPressed`. Der er ingen klasser, events eller callbacks at sætte sig ind i.

- raylib hentes automatisk af CMake med `FetchContent` (tag `5.5`), så intet skal installeres manuelt
- På Linux kræver raylib X11/OpenGL-udviklingspakker (fx `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`)
- Brikker tegnes som cirkler med et bogstav (K, Q, R, B, N, P), så der ikke skal bruges billedfiler eller specielle fonte
- Build: `cmake -B build && cmake --build build`, kør `./build/chess`

## Filstruktur

Projektet har syv filer. Kun `engine.cpp` er din; de andre rører du ikke for at lave din engine.

| Fil | Indhold | Ca. linjer |
| --- | --- | --- |
| `CMakeLists.txt` | Henter raylib, bygger `chess` og `perft` | 25 |
| `board.h` | `Color`, `PieceType`, `Piece`, `Move`, `GameResult`, klassen `Board` | 80 |
| `board.cpp` | FEN-indlæsning, trækgenerering, skak-tjek, makeMove/undoMove, resultat | 350 |
| `engine.h` | Erklæring af `evaluate()` og `bestMove()` | 15 |
| `engine.cpp` | **Din fil.** Stubs for `evaluate()` og `bestMove()` | 25 |
| `main.cpp` | Vindue, menu, input, tegning af bræt og eval bar, AI-tur | 300 |
| `perft.cpp` | Kommandolinje-test af `legalMoves()` mod kendte tal | 50 |

Afhængigheder går kun én vej: `main.cpp` bruger `board.h` og `engine.h`, `engine.cpp` bruger `board.h`, og `board.cpp` kender hverken GUI eller engine. Det betyder at engine-koden kan testes uden vindue.

## Datamodel

Brættet er et simpelt array med 64 felter, indekseret `sq = rank * 8 + file`, så a1 = 0, h1 = 7, a8 = 56 og h8 = 63. Hjælpefunktionerne `fileOf(sq)`, `rankOf(sq)` og `squareName(sq)` (giver fx `"e4"`) ligger i `board.h`.

```cpp
enum Color     { WHITE, BLACK };
enum PieceType { NONE, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING };

struct Piece {
    PieceType type = NONE;
    Color color = WHITE;     // ignoreres når type == NONE
};

struct Move {
    int from = 0;            // 0..63
    int to = 0;              // 0..63
    PieceType promotion = NONE;  // QUEEN/ROOK/BISHOP/KNIGHT ved forvandling
};

enum GameResult {
    ONGOING, WHITE_WINS, BLACK_WINS,
    DRAW_STALEMATE, DRAW_FIFTY_MOVES, DRAW_REPETITION, DRAW_MATERIAL
};
```

`Move` har bevidst kun tre felter. Om et træk er rokade eller en passant udleder `makeMove()` selv (kongen flytter to felter / bonden flytter skråt til et tomt felt). Det gør det let at bygge et `Move` i GUI'en og at sammenligne træk.

`Board` indeholder hele stillingen:

| Felt | Type | Betydning |
| --- | --- | --- |
| `squares` | `Piece[64]` | Brikkerne |
| `side` | `Color` | Hvem er i træk |
| `castleWK`, `castleWQ`, `castleBK`, `castleBQ` | `bool` | Rokaderettigheder |
| `epSquare` | `int` | Feltet bag en bonde der lige har flyttet to, ellers -1 |
| `halfmoveClock` | `int` | Træk siden sidste slag eller bondetræk (50-træksregel) |
| `history` | `std::vector<State>` | Gemte stillinger til `undoMove()` og gentagelsestjek |

`State` er en kopi af alle felter undtagen `history`. `makeMove()` pusher den nuværende `State` før trækket; `undoMove()` popper og gendanner. Det er langsommere end smart undo-logik, men kan ikke gå i stykker.

## Board API og skakregler

`legalMoves()` er den eneste kilde til lovlige træk: GUI'en, AI'en og perft-testen bruger alle den. Et træk der ikke er i listen, kan ikke spilles.

```cpp
class Board {
public:
    Board();                                 // startstilling
    void loadFEN(const std::string& fen);    // til test af bestemte stillinger

    std::vector<Move> legalMoves() const;    // alle lovlige træk for side i træk
    void makeMove(const Move& m);            // antager at m er lovligt
    void undoMove();                         // fortryder sidste makeMove

    bool isInCheck(Color c) const;           // står c's konge i skak?
    bool isSquareAttacked(int sq, Color by) const;
    GameResult result() const;               // ONGOING, mat, pat eller remis

    Piece at(int sq) const;
    Color sideToMove() const;
    // + de offentlige felter fra Datamodel
};
```

`legalMoves()` virker i to trin, så hver del er let at læse:

1. `pseudoLegalMoves()` (privat) genererer alle træk efter brikkernes bevægelsesregler, uden at tjekke om egen konge står i skak bagefter. Én lille funktion per briktype.
2. For hvert træk: kopiér brættet, lav trækket på kopien, og behold det kun hvis `isInCheck(egen farve)` er falsk. Det håndterer bundne brikker, at gå ud af skak og en passant-specialtilfælde automatisk.

Regler der skal være implementeret:

| Regel | Krav |
| --- | --- |
| Bonde | 1 frem, 2 frem fra startrækken hvis begge felter er tomme, slår skråt |
| En passant | Kun lige efter modstanderens dobbelttræk; den slåede bonde fjernes fra sit eget felt |
| Forvandling | Når bonden når sidste række, genereres 4 træk (Q, R, B, N) |
| Springer / konge | Faste spring; ikke ud over brættets kant (tjek med `fileOf`) |
| Løber / tårn / dronning | Glider til første brik eller kant; kan slå modstanderens brik |
| Rokade | Ret ikke mistet, felter mellem konge og tårn tomme, kongen står ikke i skak, går ikke gennem eller ind i et angrebet felt |
| Tab af rokaderet | Når kongen flytter, når tårnet flytter, og når tårnet bliver slået på sit startfelt |
| Skakmat | Ingen lovlige træk og side i træk står i skak |
| Pat | Ingen lovlige træk og side i træk står ikke i skak = remis |
| 50-træksregel | `halfmoveClock >= 100` = remis |
| Trefoldig gentagelse | Samme stilling (brikker, side, rokaderet, ep-felt) for 3. gang i `history` = remis |
| Utilstrækkeligt materiale | K mod K, K+L mod K, K+S mod K = remis |

`result()` tjekker i den rækkefølge: mat/pat først, derefter de tre remisregler. Remis bliver erklæret automatisk; der er ingen "tilbyd remis"-knap.

## Engine API: evaluate og bestMove

De to funktioner i `engine.cpp` er de eneste du skal skrive. Fra start returnerer `evaluate()` altid 0, og `bestMove()` returnerer et tilfældigt lovligt træk, så begge modes kan testes med det samme.

```cpp
// engine.h
#pragma once
#include "board.h"

const int MATE_SCORE = 100000;

// Evaluering i centipawns set fra HVIDS side.
// +100 = hvid står en bonde bedre, -100 = sort står en bonde bedre.
int evaluate(const Board& board);

// Trækket AI'en spiller. Kaldes kun når board.legalMoves() ikke er tom.
Move bestMove(Board& board);
```

```cpp
// engine.cpp
#include "engine.h"
#include <cstdlib>

int evaluate(const Board& board) {
    // TODO: din evaluering her (fx materiale + brikplacering)
    return 0;
}

Move bestMove(Board& board) {
    // TODO: din søgning her (fx minimax med evaluate)
    std::vector<Move> moves = board.legalMoves();
    return moves[std::rand() % moves.size()];
}
```

Kontrakt for funktionerne:

- `evaluate()` er altid fra hvids perspektiv, fordi eval baren har brug for det. Skriver du negamax, ganger du med `(board.sideToMove() == WHITE ? 1 : -1)`
- `evaluate()` kaldes kun på stillinger hvor spillet ikke er slut. GUI'en håndterer mat og remis selv
- `bestMove()` må kalde `makeMove()`/`undoMove()` på brættet under søgningen, men skal efterlade brættet uændret når den returnerer. Derfor tager den `Board&` og ikke en kopi
- Brug `MATE_SCORE` (minus antal træk til mat) for mat-stillinger i din søgning, så viser eval baren "M" i stedet for et tal
- `bestMove()` kører på GUI-tråden, så vinduet fryser mens den regner. Det er acceptabelt i denne version

## GUI, spillemodes og eval bar

Vinduet er 740 × 720 px med eval baren yderst til venstre, brættet til højre for den og en statuslinje under brættet. Hvid er altid i bunden.

| Element | Position (x, y) | Størrelse |
| --- | --- | --- |
| Eval bar | 20, 20 | 40 × 640 px |
| Bræt | 80, 20 | 640 × 640 px (felter på 80 px) |
| Statuslinje | 80, 670 | Tekst, 20 px |

**Startmenu** vises ved opstart og efter genstart. Valg med tastatur:

1. `1` = 1v1: to spillere skiftes ved samme skærm
2. `2` = Mod AI, du spiller hvid
3. `3` = Mod AI, du spiller sort

**Under spillet:**

- Klik på egen brik: vælg den, markér feltet og vis en prik på hvert målfelt fra `legalMoves()`
- Klik på et målfelt: spil trækket. Klik på en anden egen brik: vælg den i stedet. Klik andre steder: fravælg
- Forvandling: en lille boks med Q, R, B, N vises over målfeltet; trækket spilles først når der er klikket på en
- Sidste træks fra- og til-felt er farvet gult; kongen farves rød når den står i skak
- `U` fortryder: ét træk i 1v1, to træk mod AI (så det igen er din tur)
- `R` går tilbage til startmenuen og nulstiller brættet
- Klik ignoreres når det er AI'ens tur eller spillet er slut

**AI-tur:** når det er AI'ens tur og `result() == ONGOING`, tegnes én frame først (så dit træk ses), derefter kaldes `bestMove()` og trækket spilles. Spiller du sort, laver AI'en første træk med det samme.

**Eval bar:** `evaluate()` kaldes én gang efter hvert træk (og ved start), ikke hver frame. Baren er hvid nedefra og sort ovenfra:

- Hvid andel = `0.5 + clamp(eval, -1000, 1000) / 2000.0`
- Tallet vises over baren i bonder med fortegn, fx `+1.25`. Hvis `abs(eval) > MATE_SCORE - 1000` vises `M` i stedet
- Ved skakmat fyldes baren helt med vinderens farve; ved remis står den på 50 %
- Med stub-versionen står baren altid på 50 % og `+0.00`

**Statuslinje** viser mode og tilstand, fx `1v1 – Hvid i træk`, `Mod AI – Skak!`, `Skakmat – Sort vinder`, `Remis – pat`, `Remis – trefoldig gentagelse`. Ved spillets slut tilføjes `(R for ny)`.

## Test og acceptkriterier

Programmet er færdigt når perft-testen giver de præcise tal nedenfor, og alle manuelle tjek bestås. Perft tæller alle træksekvenser til en given dybde; et enkelt forkert træk i `legalMoves()` giver et forkert tal.

```cpp
// perft.cpp
long perft(Board& b, int depth) {
    if (depth == 0) return 1;
    long n = 0;
    for (const Move& m : b.legalMoves()) {
        b.makeMove(m);
        n += perft(b, depth - 1);
        b.undoMove();
    }
    return n;
}
```

`./build/perft` kører disse stillinger og skriver `OK` eller `FEJL (fik X, forventet Y)` per linje:

| Stilling (FEN) | Dybde 1 | Dybde 2 | Dybde 3 |
| --- | --- | --- | --- |
| `rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1` | 20 | 400 | 8902 |
| `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1` | 48 | 2039 | 97862 |
| `8/2p5/3p4/KP5r/1R3p2/4P3/6P1/8 w - - 0 1` | 14 | 191 | 2812 |
| `r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1` | 6 | 264 | 9467 |

Startstillingen skal desuden give 197281 på dybde 4. Hvis et tal er forkert, kan du lave en "divide" (perft per første træk) og sammenligne med Stockfishs `go perft` for at finde fejlen.

`./build/chess "<FEN>"` starter spillet fra en vilkårlig stilling, så de manuelle tjek kan laves hurtigt:

- [ ] Narremat: f3, e5, g4, Dh4 giver `Skakmat – Sort vinder`, og der kan ikke klikkes flere træk
- [ ] Pat: `7k/5Q2/6K1/8/8/8/8/8 b - - 0 1` giver straks `Remis – pat`
- [ ] Rokade gennem skak: `4k3/8/8/8/8/8/5r2/R3K2R w KQ - 0 1`, lang rokade tilbydes, kort rokade tilbydes ikke
- [ ] En passant: e4, a6, e5, d5; e5xd6 vises som lovligt træk og fjerner bonden på d5
- [ ] Forvandling: `8/P6k/8/8/8/8/8/K7 w - - 0 1`, a7–a8 viser boksen med Q, R, B, N
- [ ] Utilstrækkeligt materiale: `8/8/8/4k3/8/8/8/4K2N w - - 0 1` giver straks remis
- [ ] Trefoldig gentagelse: Sf3, Sf6, Sg1, Sg8, Sf3, Sf6, Sg1, Sg8 giver remis
- [ ] En bundet brik kan ikke flyttes, og kongen kan ikke gå ind i skak
- [ ] Mod AI som hvid og som sort: AI'en svarer med et lovligt træk hver gang, og et helt parti kan spilles til ende
- [ ] `U` og `R` virker i begge modes; eval baren står på 50 % og `+0.00` med stub-versionen
