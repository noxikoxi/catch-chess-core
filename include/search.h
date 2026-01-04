#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"

int negamax(Board &b, int depth, int ply, int alpha, int beta );
moves::Move find_best_move(Board& b, int depth);

#endif // SEARCH_H