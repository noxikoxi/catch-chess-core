#ifndef CHESS_CORE_SEARCH_COMMON_H
#define CHESS_CORE_SEARCH_COMMON_H

#include <atomic>
#include "types.h"

namespace search {
    inline std::atomic stop_search(false);
    inline U64 nodes = 0;
    inline int max_seldepth = 0;
    // Number of principal variations to report (UCI MultiPV). 1 = single best line.
    inline int multipv = 1;
    // True from "go ponder" until "ponderhit"/"stop": engines must not stop on time.
    inline std::atomic<bool> pondering(false);
    // Expected reply set by the engine after a search (0 = none); printed with bestmove.
    inline U16 ponder_move = 0;
}

#endif // CHESS_CORE_SEARCH_COMMON_H