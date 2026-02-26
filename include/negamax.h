#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"

namespace negamax {
    constexpr int MAX_PLY = 128;
    constexpr int DEPTH_LIMIT = 128;

    moves::Move find_best_move(Board& b, int max_depth, int max_time_ms=10000);
    void clear_history();
}

#endif // SEARCH_H