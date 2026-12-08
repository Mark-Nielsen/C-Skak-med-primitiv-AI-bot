// Din fil: skriv din egen evaluate() og bestMove() her.
// Resten af programmet (regler, GUI, perft) skal ikke ændres.
#include "engine.h"
#include <cstdlib>
#include <vector>

int evaluate(const Board& board) {
    // TODO: din evaluering her (fx materiale + brikplacering)
    (void)board;  // undgår advarsel om ubrugt parameter
    return 0;
}

Move bestMove(Board& board) {
    // TODO: din søgning her (fx minimax med evaluate)
    std::vector<Move> moves = board.legalMoves();
    return moves[std::rand() % moves.size()];
}
