#ifndef CHESS_CORE_SEARCH_COMMON_H
#define CHESS_CORE_SEARCH_COMMON_H

#include <atomic>
#include <functional>
#include <vector>
#include "moves.h"
#include "types.h"

namespace search {
    inline std::atomic stop_search(false);
    inline U64 nodes = 0;
    inline int max_seldepth = 0;
    // Number of principal variations to report (UCI MultiPV). 1 = single best line.
    inline int multipv = 1;
    // True from "go ponder" until "ponderhit"/"stop": engines must not stop on time.
    inline std::atomic<bool> pondering(false);
    inline U16 ponder_move = 0;

    struct RootMove {
        moves::Move move = 0;
        U64 visits = 0;
        float share = 0;  // fraction of all root visits
        float q = 0;      // expected score for the side to move, in [-1, 1]
        float prior = 0;  // policy network prior
    };

    struct SearchInfo {
        int depth = 0;
        int seldepth = 0;
        int score_cp = 0;
        // Moves to mate (negative: getting mated); 0 when the score is not a mate.
        int mate_in = 0;
        U64 nodes = 0;
        U64 nps = 0;
        int time_ms = 0;
        std::vector<moves::Move> pv;
        // Per-move statistics from engines that have them (MCTS), most visited first; empty otherwise.
        std::vector<RootMove> root_moves;
    };

    // When set, engines report completed iterations here instead of printing UCI info.
    // Set it before a search starts and leave it unchanged while one runs.
    inline std::function<void(const SearchInfo&)> on_info;
}

#endif // CHESS_CORE_SEARCH_COMMON_H