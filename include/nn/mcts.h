#ifndef CHESSENGINE_MCTS_H
#define CHESSENGINE_MCTS_H

#include <vector>
#include "nn/nn.h"
#include "moves.h"

namespace mcts {
    struct Node;

    // Leaves for batch
    inline std::vector<int32_t> leaf_nodes_idx;
    inline std::vector<Board> leaf_boards;
    inline std::vector<bool> from_cache;
    inline std::vector<Board*> boards_to_eval;
    inline std::vector<nn::Prediction> predictions;
    inline size_t batch_size;

    inline void init(const size_t size) {
        batch_size = size;
        leaf_nodes_idx.resize(size);
        leaf_boards.resize(size);
        from_cache.resize(size);
        predictions.resize(size);
        boards_to_eval.resize(size);
    }

    moves::Move mcts_search(const Board &board, int max_depth, int max_time_ms, moves::Move last_move);
}

#endif //CHESSENGINE_MCTS_H