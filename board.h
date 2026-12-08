#pragma once
#include <string>
#include <vector>

// Farver og briktyper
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

// To træk er ens hvis alle tre felter er ens
inline bool operator==(const Move& a, const Move& b) {
    return a.from == b.from && a.to == b.to && a.promotion == b.promotion;
}

enum GameResult {
    ONGOING, WHITE_WINS, BLACK_WINS,
    DRAW_STALEMATE, DRAW_FIFTY_MOVES, DRAW_REPETITION, DRAW_MATERIAL
};

// Felter nummereres sq = rank * 8 + file, så a1 = 0, h1 = 7, a8 = 56, h8 = 63
inline int fileOf(int sq) { return sq % 8; }
inline int rankOf(int sq) { return sq / 8; }

// Giver fx "e4" for felt 28
inline std::string squareName(int sq) {
    std::string name;
    name += char('a' + fileOf(sq));
    name += char('1' + rankOf(sq));
    return name;
}

inline Color opposite(Color c) { return c == WHITE ? BLACK : WHITE; }

// En kopi af hele stillingen (alt undtagen historikken).
// makeMove() gemmer en State før trækket, undoMove() gendanner den.
struct State {
    Piece squares[64];
    Color side = WHITE;
    bool castleWK = false, castleWQ = false, castleBK = false, castleBQ = false;
    int epSquare = -1;
    int halfmoveClock = 0;
};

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

    // Stillingen (se Datamodel i Spec.md)
    Piece squares[64];
    Color side = WHITE;
    bool castleWK = false, castleWQ = false, castleBK = false, castleBQ = false;
    int epSquare = -1;          // feltet bag en bonde der lige har flyttet to, ellers -1
    int halfmoveClock = 0;      // træk siden sidste slag eller bondetræk
    std::vector<State> history; // gemte stillinger til undoMove() og gentagelsestjek

private:
    State saveState() const;
    void restoreState(const State& s);
    void applyMove(const Move& m);           // laver trækket uden at røre history

    std::vector<Move> pseudoLegalMoves() const;
    void addPawnMoves(int sq, std::vector<Move>& moves) const;
    void addKnightMoves(int sq, std::vector<Move>& moves) const;
    void addBishopMoves(int sq, std::vector<Move>& moves) const;
    void addRookMoves(int sq, std::vector<Move>& moves) const;
    void addQueenMoves(int sq, std::vector<Move>& moves) const;
    void addKingMoves(int sq, std::vector<Move>& moves) const;
    void addCastlingMoves(std::vector<Move>& moves) const;

    // Fælles hjælpere til springer/konge (faste skridt) og løber/tårn/dronning (glid)
    void addStepMoves(int sq, const int steps[][2], int count, std::vector<Move>& moves) const;
    void addSlideMoves(int sq, const int dirs[][2], int count, std::vector<Move>& moves) const;

    int findKing(Color c) const;
    int repetitionCount() const;
    bool insufficientMaterial() const;
};
