// Din fil: skriv din egen evaluate() og bestMove() her.
// Resten af programmet (regler, GUI, perft) skal ikke ændres.
#include "engine.h"
#include <cstdlib>
#include <vector>

// Grund værdi for alle brikker.
// NONE = 0, PAWN = 1, KNIGHT = 2, BISHOP = 3, ROOK = 4, QUEEN = 5, KING = 6 (kan ikke tages.)
const int PIECE_VALUE[7] = { 0, 100, 300, 310, 500, 800, 0 };

// Bonus for central position for en hest.
// Hvid hest: første række = rank 1 = hvids baglinje
const int KNIGHT_PST_WHITE[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50,
};

// Sort: samme rækker, omvendt rækkefølge
const int KNIGHT_PST_BLACK[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50,
};

//- er fordel til sort, + er fordel til hvid
int evaluate(const Board& board) {
    int eval{0};
    for (int sq = 0; sq < 64; sq++) {
        Piece p = board.at(sq);
        // Hvis plads tom, så spring videre til næste plads.
        if (p.type == NONE) {
            continue;
        } 

        // Heste logik. Jo mere central den er jo bedre:
        // Set fra hvids side, a1 = indeks 0 (samme som dit board: sq = rank*8 + file)
        if (p.type == KNIGHT) {
            if (p.color == WHITE) {
                eval += KNIGHT_PST_WHITE[sq];
            } else {
                eval -= KNIGHT_PST_BLACK[sq];
            }
        }   
        
        // Tjekker om midten er optaget og øger position vurdering lidt til den side som kontrollere midten.
        // Midten vurderes som mere værdifuld uanset brik der er placeret der. 
        // Tilføjer ikke mere for heste, da de allerede har egen bonus
        if (sq == 27 || sq == 28 || sq == 35 || sq == 36) {
            if (p.type != KNIGHT) {
                if (p.color == WHITE) {
                    eval += 10;
                } else {
                    eval -= 10;
                }
            }
        }
        // Regner værdi af alle sorts brikker.
        
        int sign = (p.color == WHITE) ? 1 : -1;
        // P.type giver bare en enum, så altså et tal af brikken som passer med positon i PIECE_VALUE.
        eval += sign * PIECE_VALUE[p.type];
    }
    return eval;
}

Move bestMove(Board& board) {
    const int depth = 5;
    std::vector<Move> moves = board.legalMoves();
    bool white = board.sideToMove() == WHITE;

    Move best_move = moves[0];
    int best_score = white ? -1000000 : 1000000;

    for (const Move& move : moves) {
        board.makeMove(move);
        int score = cal_next_move(board, depth - 1);
        board.undoMove();

        if ((white && score > best_score) || (!white && score < best_score)) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// recursive next move calculator. højeste score returneres. for hele dybten returnes. 
// værdi bruges i bedst move, til at gemme bedste sti at gå ned af.
int cal_next_move(Board& board, int depth) {
    std::vector<Move> moves = board.legalMoves();

    // Ingen lovelige træk i positionen.
    if (moves.empty()) {
        if (board.isInCheck(board.sideToMove())) {
            // tjekker om move kan give hurtig skatmat.
            return board.sideToMove() == WHITE ? -(MATE_SCORE + depth) : (MATE_SCORE + depth);
        }
        return 0;
    }

    // Bunden af rekursionen
    if (depth == 0) {
        return evaluate(board);
    }
    // tjekker om vid skal bevæge sig eller ej.
    bool white = board.sideToMove() == WHITE;
    int best = white ? -1000000 : 1000000;

    // tjekker alle moves og deres depth moves under igennem og returnere bedste værdi. Bedste værdi returneres helt tilbage.
    for (const Move& move : moves) {
        board.makeMove(move);
        // Tjekker bedste træk for modsatte side af den sidste der lavede træk på boarded.
        int score = cal_next_move(board, depth - 1);
        board.undoMove();

        if (white && score > best) best = score;
        if (!white && score < best) best = score;
    }
    return best;
}