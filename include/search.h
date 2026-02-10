#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"

namespace search {
    extern U64 nodes;
    extern int max_seldepth;
    extern long time_limit_ms;
    extern bool stop_search;
    constexpr int MAX_PLY = 128;
    constexpr int DEPTH_LIMIT = 128;

    int negamax(Board &b, int depth, int ply, int alpha, int beta );
    moves::Move find_best_move(Board& b, int max_depth, int max_time_ms=10000);
    void clear_history();
}

#endif // SEARCH_H