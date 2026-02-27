#ifndef CHESSENGINE_MCTS_H
#define CHESSENGINE_MCTS_H

#include "moves.h"

namespace mcts {
    moves::Move mcts_search(const Board &board, int max_depth, int max_time_ms);
}

#endif //CHESSENGINE_MCTS_H