#ifndef CHESSENGINE_SEARCH_COMMON_H
#define CHESSENGINE_SEARCH_COMMON_H

#include <atomic>
#include "types.h"

namespace search {
    inline std::atomic stop_search(false);
    inline U64 nodes = 0;
    inline int max_seldepth = 0;
}

#endif //CHESSENGINE_SEARCH_COMMON_H