// Kommandolinje-test af legalMoves() mod kendte perft-tal.
//   ./perft                 kører alle test-stillinger
//   ./perft "<FEN>" <dybde> laver en "divide" (perft per første træk)
#include "board.h"
#include <cstdio>
#include <cstdlib>
#include <string>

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

// Træk i samme format som Stockfish, fx "e2e4" eller "a7a8q"
std::string moveName(const Move& m) {
    std::string s = squareName(m.from) + squareName(m.to);
    if (m.promotion == QUEEN)  s += "q";
    if (m.promotion == ROOK)   s += "r";
    if (m.promotion == BISHOP) s += "b";
    if (m.promotion == KNIGHT) s += "n";
    return s;
}

struct PerftTest {
    const char* fen;
    int depth;
    long expected;
};

int main(int argc, char** argv) {
    // Divide-mode
    if (argc >= 3) {
        Board b;
        b.loadFEN(argv[1]);
        int depth = std::atoi(argv[2]);
        long total = 0;
        for (const Move& m : b.legalMoves()) {
            b.makeMove(m);
            long n = perft(b, depth - 1);
            b.undoMove();
            std::printf("%s: %ld\n", moveName(m).c_str(), n);
            total += n;
        }
        std::printf("\nI alt: %ld\n", total);
        return 0;
    }

    const char* start  = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    const char* kiwi   = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
    // NB: Spec.md skriver "8/2p5/3p4/KP5r/1R3p2/4P3/6P1/8", som mangler den sorte
    // konge. Tallene 14/191/2812 hører til den kendte perft-stilling 3 herunder.
    const char* endgame = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
    const char* promo  = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";

    PerftTest tests[] = {
        { start, 1, 20 },    { start, 2, 400 },    { start, 3, 8902 },   { start, 4, 197281 },
        { kiwi, 1, 48 },     { kiwi, 2, 2039 },    { kiwi, 3, 97862 },
        { endgame, 1, 14 },  { endgame, 2, 191 },  { endgame, 3, 2812 },
        { promo, 1, 6 },     { promo, 2, 264 },    { promo, 3, 9467 },
    };

    int failures = 0;
    for (const PerftTest& t : tests) {
        Board b;
        b.loadFEN(t.fen);
        long n = perft(b, t.depth);
        if (n == t.expected) {
            std::printf("OK    dybde %d  %s\n", t.depth, t.fen);
        } else {
            std::printf("FEJL (fik %ld, forventet %ld)  dybde %d  %s\n", n, t.expected, t.depth, t.fen);
            failures++;
        }
    }
    return failures == 0 ? 0 : 1;
}
