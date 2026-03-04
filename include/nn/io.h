#ifndef CHESSENGINE_ENCODER_H
#define CHESSENGINE_ENCODER_H

#include <torch/torch.h>
#include <tuple>
#include "board.h"
#include "config.h"

namespace nn {
    struct RawPrediction {
        at::Tensor policy;
        float moves_left;
        float value;
    };
    struct Prediction {
        float value;
        float moves_left;
        alignas(64) std::array<std::pair<moves::Move, at::BFloat16>, config::MAX_LEGAL_MOVES> legal_policy;
        size_t n_moves;
    };

    // sq_from, sq_to, promotion_piece
    std::tuple<int, int, int> process_move(int value);
    std::tuple<int, int, int> process_move_73(int value);
    torch::Tensor board_to_tensor(const Board& board);
    U16 get_net_move_index(moves::Move move);
    U16 get_net_move_index_73(moves::Move move);
    void softmax_policy(Prediction& pred);
}

#endif //CHESSENGINE_ENCODER_H