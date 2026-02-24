#ifndef CHESSENGINE_ENCODER_H
#define CHESSENGINE_ENCODER_H

#include <torch/torch.h>
#include <tuple>
#include "board.h"


namespace nn {
    // sq_from, sq_to, promotion_piece
    std::tuple<int, int, int> process_move(int value);
    torch::Tensor board_to_tensor(const Board& board);
}

#endif //CHESSENGINE_ENCODER_H