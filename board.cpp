#include "board.h"
#include <cctype>
#include <sstream>

// ---------- Hjælpefunktioner ----------

// Ligger (file, rank) inde på brættet?
static bool onBoard(int file, int rank) {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

static int makeSquare(int file, int rank) {
    return rank * 8 + file;
}

// Spring og kongeskridt som (file, rank)-forskydninger
static const int KNIGHT_STEPS[8][2] = {
    {1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}
};
static const int KING_STEPS[8][2] = {
    {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}
};

// Glideretninger
static const int ROOK_DIRS[4][2]   = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
static const int BISHOP_DIRS[4][2] = { {1, 1}, {1, -1}, {-1, 1}, {-1, -1} };

// ---------- Opsætning ----------

Board::Board() {
    loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

void Board::loadFEN(const std::string& fen) {
    std::istringstream in(fen);
    std::string placement, sideStr, castling, ep;
    int halfmove = 0;
    in >> placement >> sideStr >> castling >> ep >> halfmove;

    // Tøm brættet
    for (int sq = 0; sq < 64; sq++) squares[sq] = Piece();

    // FEN starter med 8. række og går nedad; inden for en række fra a til h
    int file = 0;
    int rank = 7;
    for (char c : placement) {
        if (c == '/') {
            rank--;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
        } else {
            Piece p;
            p.color = (c >= 'A' && c <= 'Z') ? WHITE : BLACK;
            char lower = (char)std::tolower(c);
            if (lower == 'p') p.type = PAWN;
            if (lower == 'n') p.type = KNIGHT;
            if (lower == 'b') p.type = BISHOP;
            if (lower == 'r') p.type = ROOK;
            if (lower == 'q') p.type = QUEEN;
            if (lower == 'k') p.type = KING;
            if (onBoard(file, rank)) squares[makeSquare(file, rank)] = p;
            file++;
        }
    }

    side = (sideStr == "b") ? BLACK : WHITE;

    castleWK = castling.find('K') != std::string::npos;
    castleWQ = castling.find('Q') != std::string::npos;
    castleBK = castling.find('k') != std::string::npos;
    castleBQ = castling.find('q') != std::string::npos;

    epSquare = -1;
    if (ep.size() == 2) {
        epSquare = makeSquare(ep[0] - 'a', ep[1] - '1');
    }

    halfmoveClock = halfmove;
    history.clear();
}

Piece Board::at(int sq) const {
    return squares[sq];
}

Color Board::sideToMove() const {
    return side;
}

// ---------- Angreb og skak ----------

bool Board::isSquareAttacked(int sq, Color by) const {
    int file = fileOf(sq);
    int rank = rankOf(sq);

    // Bønder: en hvid bonde angriber skråt opad, så den står en række under feltet
    int pawnRank = (by == WHITE) ? rank - 1 : rank + 1;
    for (int df = -1; df <= 1; df += 2) {
        if (onBoard(file + df, pawnRank)) {
            Piece p = squares[makeSquare(file + df, pawnRank)];
            if (p.type == PAWN && p.color == by) return true;
        }
    }

    // Springere
    for (int i = 0; i < 8; i++) {
        int f = file + KNIGHT_STEPS[i][0];
        int r = rank + KNIGHT_STEPS[i][1];
        if (onBoard(f, r)) {
            Piece p = squares[makeSquare(f, r)];
            if (p.type == KNIGHT && p.color == by) return true;
        }
    }

    // Konge
    for (int i = 0; i < 8; i++) {
        int f = file + KING_STEPS[i][0];
        int r = rank + KING_STEPS[i][1];
        if (onBoard(f, r)) {
            Piece p = squares[makeSquare(f, r)];
            if (p.type == KING && p.color == by) return true;
        }
    }

    // Tårn og dronning langs rækker og linjer
    for (int i = 0; i < 4; i++) {
        int f = file + ROOK_DIRS[i][0];
        int r = rank + ROOK_DIRS[i][1];
        while (onBoard(f, r)) {
            Piece p = squares[makeSquare(f, r)];
            if (p.type != NONE) {
                if (p.color == by && (p.type == ROOK || p.type == QUEEN)) return true;
                break;  // første brik blokerer
            }
            f += ROOK_DIRS[i][0];
            r += ROOK_DIRS[i][1];
        }
    }

    // Løber og dronning langs diagonaler
    for (int i = 0; i < 4; i++) {
        int f = file + BISHOP_DIRS[i][0];
        int r = rank + BISHOP_DIRS[i][1];
        while (onBoard(f, r)) {
            Piece p = squares[makeSquare(f, r)];
            if (p.type != NONE) {
                if (p.color == by && (p.type == BISHOP || p.type == QUEEN)) return true;
                break;
            }
            f += BISHOP_DIRS[i][0];
            r += BISHOP_DIRS[i][1];
        }
    }

    return false;
}

int Board::findKing(Color c) const {
    for (int sq = 0; sq < 64; sq++) {
        if (squares[sq].type == KING && squares[sq].color == c) return sq;
    }
    return -1;
}

bool Board::isInCheck(Color c) const {
    int king = findKing(c);
    if (king < 0) return false;  // ingen konge (kun i mærkelige test-stillinger)
    return isSquareAttacked(king, opposite(c));
}

// ---------- Pseudo-lovlige træk ----------

std::vector<Move> Board::pseudoLegalMoves() const {
    std::vector<Move> moves;
    for (int sq = 0; sq < 64; sq++) {
        Piece p = squares[sq];
        if (p.type == NONE || p.color != side) continue;
        if (p.type == PAWN)   addPawnMoves(sq, moves);
        if (p.type == KNIGHT) addKnightMoves(sq, moves);
        if (p.type == BISHOP) addBishopMoves(sq, moves);
        if (p.type == ROOK)   addRookMoves(sq, moves);
        if (p.type == QUEEN)  addQueenMoves(sq, moves);
        if (p.type == KING)   addKingMoves(sq, moves);
    }
    addCastlingMoves(moves);
    return moves;
}

// Tilføjer et bondetræk; når bonden når sidste række bliver det til 4 forvandlingstræk
static void addPawnMove(int from, int to, std::vector<Move>& moves) {
    int toRank = rankOf(to);
    if (toRank == 7 || toRank == 0) {
        PieceType promos[4] = { QUEEN, ROOK, BISHOP, KNIGHT };
        for (PieceType promo : promos) {
            Move m;
            m.from = from;
            m.to = to;
            m.promotion = promo;
            moves.push_back(m);
        }
    } else {
        Move m;
        m.from = from;
        m.to = to;
        moves.push_back(m);
    }
}

void Board::addPawnMoves(int sq, std::vector<Move>& moves) const {
    int file = fileOf(sq);
    int rank = rankOf(sq);
    int dir = (side == WHITE) ? 1 : -1;        // hvid går op, sort går ned
    int startRank = (side == WHITE) ? 1 : 6;

    // Ét felt frem
    if (onBoard(file, rank + dir) && squares[makeSquare(file, rank + dir)].type == NONE) {
        addPawnMove(sq, makeSquare(file, rank + dir), moves);

        // To felter frem fra startrækken, hvis begge felter er tomme
        if (rank == startRank && squares[makeSquare(file, rank + 2 * dir)].type == NONE) {
            addPawnMove(sq, makeSquare(file, rank + 2 * dir), moves);
        }
    }

    // Slag skråt frem (også en passant)
    for (int df = -1; df <= 1; df += 2) {
        int f = file + df;
        int r = rank + dir;
        if (!onBoard(f, r)) continue;
        int target = makeSquare(f, r);
        Piece p = squares[target];
        if (p.type != NONE && p.color != side) {
            addPawnMove(sq, target, moves);
        } else if (target == epSquare) {
            addPawnMove(sq, target, moves);
        }
    }
}

void Board::addStepMoves(int sq, const int steps[][2], int count, std::vector<Move>& moves) const {
    for (int i = 0; i < count; i++) {
        int f = fileOf(sq) + steps[i][0];
        int r = rankOf(sq) + steps[i][1];
        if (!onBoard(f, r)) continue;
        int target = makeSquare(f, r);
        Piece p = squares[target];
        if (p.type == NONE || p.color != side) {
            Move m;
            m.from = sq;
            m.to = target;
            moves.push_back(m);
        }
    }
}

void Board::addSlideMoves(int sq, const int dirs[][2], int count, std::vector<Move>& moves) const {
    for (int i = 0; i < count; i++) {
        int f = fileOf(sq) + dirs[i][0];
        int r = rankOf(sq) + dirs[i][1];
        while (onBoard(f, r)) {
            int target = makeSquare(f, r);
            Piece p = squares[target];
            if (p.type == NONE || p.color != side) {
                Move m;
                m.from = sq;
                m.to = target;
                moves.push_back(m);
            }
            if (p.type != NONE) break;  // stop ved første brik
            f += dirs[i][0];
            r += dirs[i][1];
        }
    }
}

void Board::addKnightMoves(int sq, std::vector<Move>& moves) const {
    addStepMoves(sq, KNIGHT_STEPS, 8, moves);
}

void Board::addBishopMoves(int sq, std::vector<Move>& moves) const {
    addSlideMoves(sq, BISHOP_DIRS, 4, moves);
}

void Board::addRookMoves(int sq, std::vector<Move>& moves) const {
    addSlideMoves(sq, ROOK_DIRS, 4, moves);
}

void Board::addQueenMoves(int sq, std::vector<Move>& moves) const {
    addSlideMoves(sq, BISHOP_DIRS, 4, moves);
    addSlideMoves(sq, ROOK_DIRS, 4, moves);
}

void Board::addKingMoves(int sq, std::vector<Move>& moves) const {
    addStepMoves(sq, KING_STEPS, 8, moves);
}

void Board::addCastlingMoves(std::vector<Move>& moves) const {
    Color enemy = opposite(side);
    int rank = (side == WHITE) ? 0 : 7;
    int king = makeSquare(4, rank);
    bool canKingSide  = (side == WHITE) ? castleWK : castleBK;
    bool canQueenSide = (side == WHITE) ? castleWQ : castleBQ;

    // Kongen skal stå på e-linjen og må ikke stå i skak
    if (squares[king].type != KING || squares[king].color != side) return;
    if (!canKingSide && !canQueenSide) return;
    if (isSquareAttacked(king, enemy)) return;

    // Kort rokade: f og g tomme, og kongen går ikke gennem eller ind i et angrebet felt
    if (canKingSide) {
        int f = makeSquare(5, rank);
        int g = makeSquare(6, rank);
        Piece rook = squares[makeSquare(7, rank)];
        if (rook.type == ROOK && rook.color == side &&
            squares[f].type == NONE && squares[g].type == NONE &&
            !isSquareAttacked(f, enemy) && !isSquareAttacked(g, enemy)) {
            Move m;
            m.from = king;
            m.to = g;
            moves.push_back(m);
        }
    }

    // Lang rokade: b, c og d tomme; kongen går over d til c
    if (canQueenSide) {
        int b = makeSquare(1, rank);
        int c = makeSquare(2, rank);
        int d = makeSquare(3, rank);
        Piece rook = squares[makeSquare(0, rank)];
        if (rook.type == ROOK && rook.color == side &&
            squares[b].type == NONE && squares[c].type == NONE && squares[d].type == NONE &&
            !isSquareAttacked(d, enemy) && !isSquareAttacked(c, enemy)) {
            Move m;
            m.from = king;
            m.to = c;
            moves.push_back(m);
        }
    }
}

// ---------- Lovlige træk ----------

std::vector<Move> Board::legalMoves() const {
    std::vector<Move> legal;
    State current = saveState();

    // Én testkopi uden historik, så vi ikke kopierer hele history for hvert træk
    Board test;
    for (const Move& m : pseudoLegalMoves()) {
        test.restoreState(current);
        test.applyMove(m);
        // Behold kun trækket hvis egen konge ikke står i skak bagefter
        if (!test.isInCheck(side)) legal.push_back(m);
    }
    return legal;
}

// ---------- Lav og fortryd træk ----------

State Board::saveState() const {
    State s;
    for (int sq = 0; sq < 64; sq++) s.squares[sq] = squares[sq];
    s.side = side;
    s.castleWK = castleWK;
    s.castleWQ = castleWQ;
    s.castleBK = castleBK;
    s.castleBQ = castleBQ;
    s.epSquare = epSquare;
    s.halfmoveClock = halfmoveClock;
    return s;
}

void Board::restoreState(const State& s) {
    for (int sq = 0; sq < 64; sq++) squares[sq] = s.squares[sq];
    side = s.side;
    castleWK = s.castleWK;
    castleWQ = s.castleWQ;
    castleBK = s.castleBK;
    castleBQ = s.castleBQ;
    epSquare = s.epSquare;
    halfmoveClock = s.halfmoveClock;
}

void Board::makeMove(const Move& m) {
    history.push_back(saveState());
    applyMove(m);
}

void Board::undoMove() {
    if (history.empty()) return;
    restoreState(history.back());
    history.pop_back();
}

void Board::applyMove(const Move& m) {
    Piece piece = squares[m.from];
    Piece captured = squares[m.to];
    bool isPawn = piece.type == PAWN;
    bool isCapture = captured.type != NONE;

    // En passant: bonden går skråt til et tomt felt. Den slåede bonde står
    // på samme række som vores bonde startede, på målfeltets linje.
    if (isPawn && fileOf(m.from) != fileOf(m.to) && captured.type == NONE) {
        squares[makeSquare(fileOf(m.to), rankOf(m.from))] = Piece();
        isCapture = true;
    }

    // Rokade: kongen flytter to felter, så tårnet flyttes med
    if (piece.type == KING && (fileOf(m.to) - fileOf(m.from) == 2 || fileOf(m.from) - fileOf(m.to) == 2)) {
        int rank = rankOf(m.from);
        if (fileOf(m.to) == 6) {   // kort rokade: tårn h -> f
            squares[makeSquare(5, rank)] = squares[makeSquare(7, rank)];
            squares[makeSquare(7, rank)] = Piece();
        } else {                   // lang rokade: tårn a -> d
            squares[makeSquare(3, rank)] = squares[makeSquare(0, rank)];
            squares[makeSquare(0, rank)] = Piece();
        }
    }

    // Flyt brikken (og forvandl den hvis trækket er en forvandling)
    squares[m.to] = piece;
    squares[m.from] = Piece();
    if (m.promotion != NONE) squares[m.to].type = m.promotion;

    // Rokaderet mistes når kongen flytter ...
    if (piece.type == KING) {
        if (piece.color == WHITE) { castleWK = false; castleWQ = false; }
        else                      { castleBK = false; castleBQ = false; }
    }
    // ... og når noget flytter fra eller til et tårns startfelt
    // (dækker både at tårnet flytter, og at det bliver slået)
    if (m.from == 0  || m.to == 0)  castleWQ = false;  // a1
    if (m.from == 7  || m.to == 7)  castleWK = false;  // h1
    if (m.from == 56 || m.to == 56) castleBQ = false;  // a8
    if (m.from == 63 || m.to == 63) castleBK = false;  // h8

    // En passant-felt: kun lige efter et dobbelt bondetræk
    epSquare = -1;
    if (isPawn && (m.to - m.from == 16 || m.from - m.to == 16)) {
        epSquare = (m.from + m.to) / 2;
    }

    // 50-træksregel: nulstil ved slag eller bondetræk
    if (isPawn || isCapture) halfmoveClock = 0;
    else halfmoveClock++;

    side = opposite(side);
}

// ---------- Spillets resultat ----------

// Hvor mange gange er den nuværende stilling set (inkl. nu)?
// Stillinger sammenlignes på brikker, side, rokaderet og ep-felt.
int Board::repetitionCount() const {
    int count = 1;
    for (const State& s : history) {
        bool same = s.side == side &&
                    s.castleWK == castleWK && s.castleWQ == castleWQ &&
                    s.castleBK == castleBK && s.castleBQ == castleBQ &&
                    s.epSquare == epSquare;
        for (int sq = 0; sq < 64 && same; sq++) {
            if (s.squares[sq].type != squares[sq].type) same = false;
            else if (squares[sq].type != NONE && s.squares[sq].color != squares[sq].color) same = false;
        }
        if (same) count++;
    }
    return count;
}

// K mod K, K+L mod K eller K+S mod K
bool Board::insufficientMaterial() const {
    int others = 0;          // antal brikker ud over de to konger
    bool onlyMinor = true;   // er de alle løbere eller springere?
    for (int sq = 0; sq < 64; sq++) {
        PieceType t = squares[sq].type;
        if (t == NONE || t == KING) continue;
        others++;
        if (t != BISHOP && t != KNIGHT) onlyMinor = false;
    }
    if (others == 0) return true;
    if (others == 1 && onlyMinor) return true;
    return false;
}

GameResult Board::result() const {
    // Først mat og pat
    if (legalMoves().empty()) {
        if (isInCheck(side)) return side == WHITE ? BLACK_WINS : WHITE_WINS;
        return DRAW_STALEMATE;
    }
    // Derefter de tre remisregler
    if (halfmoveClock >= 100) return DRAW_FIFTY_MOVES;
    if (repetitionCount() >= 3) return DRAW_REPETITION;
    if (insufficientMaterial()) return DRAW_MATERIAL;
    return ONGOING;
}
