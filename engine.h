#pragma once
#include "board.h"

const int MATE_SCORE = 100000;

// Evaluering i centipawns set fra HVIDS side.
// +100 = hvid står en bonde bedre, -100 = sort står en bonde bedre.
int evaluate(const Board& board);

// Trækket AI'en spiller. Kaldes kun når board.legalMoves() ikke er tom.
Move bestMove(Board& board);

int cal_next_move(Board& board, int depth, int alpha, int beta);