#ifndef CHESSENGINE_MCTS_H
#define CHESSENGINE_MCTS_H

#include "moves.h"

namespace mcts {
    moves::Move find_best_move(Board &board, int max_depth, int max_time_ms);
}

#endif //CHESSENGINE_MCTS_H