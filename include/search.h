#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"
#include "chrono"

namespace search {
    extern U64 nodes;
    extern long time_limit_ms;
    constexpr int MAX_PLY = 128;
}

int negamax(Board &b, int depth, int ply, int alpha, int beta );
moves::Move find_best_move(Board& b, int max_depth, int max_time_ms=10000);

#endif // SEARCH_H