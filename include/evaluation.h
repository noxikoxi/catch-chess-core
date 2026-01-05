#ifndef EVALUATION_H
#define EVALUATION_H
#include "board.h"

constexpr int PIECE_VALUES[6] = {1, 3, 3, 5, 9, 0};

int evaluate_board(const Board &b);

#endif // EVALUATION_H