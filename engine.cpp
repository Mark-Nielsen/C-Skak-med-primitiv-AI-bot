// Din fil: skriv din egen evaluate() og bestMove() her.
// Resten af programmet (regler, GUI, perft) skal ikke ændres.
#include "engine.h"
#include <cstdlib>
#include <vector>


//- er fordel til sort, + er fordel til hvid
int evaluate(const Board& board) {
    int eval{0};
    for (int sq = 0; sq < 64; sq++) {
        Piece p = board.at(sq);
        // Hvis plads tom, så spring videre til næste plads.
        if (p.type == NONE) {
            continue;
        } 
        // Regner værdi af alle sorts brikker.
        if (p.type == PAWN && p.color == BLACK) {
            eval -= 100;
        } else if (p.type == KNIGHT && p.color == BLACK) {
            eval -= 300;
        } else if (p.type == BISHOP && p.color == BLACK) {
            eval -= 310;
        } else if (p.type == ROOK && p.color == BLACK) {
            eval -= 500;
        } else if (p.type == QUEEN && p.color == BLACK) {
            eval -= 800;
        }

        // Regner værdi af alle hvids brikker.
        if (p.type == PAWN && p.color == WHITE) {
            eval += 100;
        } else if (p.type == KNIGHT && p.color == WHITE) {
            eval += 300;
        } else if (p.type == BISHOP && p.color == WHITE) {
            eval += 310;
        } else if (p.type == ROOK && p.color == WHITE) {
            eval += 500;
        } else if (p.type == QUEEN && p.color == WHITE) {
            eval += 800;
        }
    }
    return eval;
}

Move bestMove(Board& board) {
    const int depth = 4;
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