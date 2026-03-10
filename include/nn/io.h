#ifndef CHESSENGINE_ENCODER_H
#define CHESSENGINE_ENCODER_H

#include <torch/torch.h>
#include <tuple>
#include "board.h"
#include "config.h"

namespace nn {
    struct RawPrediction {
        at::Tensor policy;
        float value;
    };
    struct Prediction {
        float value;
        alignas(64) std::array<std::pair<moves::Move, at::BFloat16>, config::MAX_LEGAL_MOVES> legal_policy;
        size_t n_moves;
    };

    extern U16 move_encoding_lut[64][64][8];

    // sq_from, sq_to, promotion_piece
    std::tuple<int, int, int> process_move(int value);
    torch::Tensor board_to_tensor(const Board& board);
    U16 get_net_move_index(moves::Move move);
    void softmax_policy(Prediction& pred);

    inline U16 get_net_move_index_73(const moves::Move move) {
        const auto from = moves::get_from(move);
        const auto to = moves::get_to(move);
        const auto piece = moves::get_promoted_piece(moves::get_flag(move));

        // O(1) time complexity
        return move_encoding_lut[from][to][piece];
    }

    void init_move_encoding_lut();
}

#endif //CHESSENGINE_ENCODER_H