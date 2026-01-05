#ifndef EVALUATION_H
#define EVALUATION_H
#include "board.h"

constexpr int PIECE_VALUES[6] = {100, 300, 320, 500, 900, 0};

int evaluate_board(const Board &b);

#endif // EVALUATION_H