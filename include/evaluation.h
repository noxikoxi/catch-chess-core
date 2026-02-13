#ifndef EVALUATION_H
#define EVALUATION_H
#include "board.h"

constexpr int PIECE_VALUES[6] = {100, 300, 320, 500, 900, 0};

void precompute_evaluation_masks();

int evaluate_board(const Board &b);
// Static Exchange Evaluation
int see(const Board &b, moves::Move m);

#endif // EVALUATION_H