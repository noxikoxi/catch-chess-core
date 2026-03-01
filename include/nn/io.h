#ifndef CHESSENGINE_ENCODER_H
#define CHESSENGINE_ENCODER_H

#include <torch/torch.h>
#include <tuple>
#include <vector>
#include "board.h"

namespace nn {
    struct RawPrediction {
        at::Tensor policy;
        float value;
    };
    struct Prediction {
        float value;
        alignas(64) std::pair<moves::Move, float> legal_policy[256];
        size_t n_moves;
    };

    // sq_from, sq_to, promotion_piece
    std::tuple<int, int, int> process_move(int value);
    torch::Tensor board_to_tensor(const Board& board);
    U16 get_net_move_index(moves::Move move);
    void softmax_policy(Prediction& pred);
}

#endif //CHESSENGINE_ENCODER_H