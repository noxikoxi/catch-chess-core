#include "nn/io.h"
#include "types.h"
#include "bitboard.h"
#include "board.h"

namespace nn {

    inline void fill_table(float* table_ptr, U64 bb) {
        while (bb) {
            const auto sq = get_lsb_index(bb);
            table_ptr[sq] = 1.0f;
            unset_lsb(bb);
        }
    }

    torch::Tensor board_to_tensor(const Board& board) {
        const auto tensor = torch::zeros({1, 20, 8, 8}); // FP32 by default
        auto* current_table = tensor.data_ptr<float>();

        // # Pieces (0 - 11)
        for (const auto color: {WHITE, BLACK}){
            for (int piece_type = 0; piece_type < 6; ++piece_type) {
                const U64 bb = board.get_piece_bitboard(color, static_cast<PIECE_TYPE>(piece_type));
                fill_table(current_table, bb);
                current_table += 64;
            }
        }

        // Turn (12)
        if (board.color_to_move == BLACK) {
            std::fill_n(current_table, 64, 1.0f);
        }
        current_table += 64;

        // Castlings (13-16)
        if (board.has_castling_rights<true>(WHITE))  std::fill_n(current_table, 64, 1.0f);
        current_table += 64;
        if (board.has_castling_rights<false>(WHITE)) std::fill_n(current_table, 64, 1.0f);
        current_table += 64;
        if (board.has_castling_rights<true>(WHITE)) std::fill_n(current_table, 64, 1.0f);
        current_table += 64;
        if (board.has_castling_rights<false>(WHITE)) std::fill_n(current_table, 64, 1.0f);
        current_table += 64;

        // En Passant (17)
        if (const int ep_sq = board.en_passant_square; ep_sq != -1) {
            current_table[ep_sq] = 1.0f;
        }
        current_table += 64;

        // Halfmove clock (18)
        constexpr U8 max_hm = 100;
        const float hm = static_cast<float>(std::min(board.get_moves_without_capture(), max_hm)) / 100.0f;
        std::fill_n(current_table, 64, hm);
        current_table += 64;

        // Repetitions (19)
        if (board.is_repetition(2)) {
            std::fill_n(current_table, 64, 1.0f);
        }
        return tensor.to(torch::kBFloat16);
    }

    U16 get_net_move_index(const moves::Move move) {
        const auto from = moves::get_from(move);
        const auto to = moves::get_to(move);
        const auto piece = moves::get_promoted_piece(moves::get_flag(move));

        if (piece != NO_PIECE and piece != QUEEN) {
            if (piece == KNIGHT) return 4096 + to;
            if (piece == BISHOP) return 4160 + to;
            if (piece == ROOK)   return 4224 + to;
        }
        return (from << 6) | to; // from * 64 + to
    }

    void softmax_policy(Prediction &pred) {
        if (pred.n_moves == 0) return;

        // Find logit max (numerical stability)
        float max_logit = -std::numeric_limits<float>::infinity();
        for (size_t i = 0; i < pred.n_moves; ++i) {
            if (pred.legal_policy[i].second > max_logit) {
                max_logit = pred.legal_policy[i].second;
            }
        }

        // Compute exp(logit - max) and sum them up
        float sum_exp = 0.0f;
        for (size_t i = 0; i < pred.n_moves; ++i) {
            // Replace the logit with its exponent directly in the pair
            const float e = std::exp(pred.legal_policy[i].second - max_logit);
            pred.legal_policy[i].second = e;
            sum_exp += e;
        }

        // Normalization
        const float inv_sum_exp = 1.0f / sum_exp; // Multiplication is faster than division
        for (size_t i = 0; i < pred.n_moves; ++i) {
            pred.legal_policy[i].second *= inv_sum_exp;
        }
    }


    std::tuple<int, int, int>  process_move(const int value) {
        const int from_sq = value / 64;
        int to_sq = value % 64;

        // default promotion
        PIECE_TYPE promotion_piece = QUEEN;

        if (value >= 4096) {
            const int promotion_type = (value - 4096) / 64;
            // 0 = Knight, 1 = Bishop, 2 = Rook
            if (promotion_type == 0) promotion_piece = KNIGHT;
            else if (promotion_type == 1) promotion_piece = BISHOP;
            else if (promotion_type == 2) promotion_piece = ROOK;

            to_sq = value % 64;
        }

        return {from_sq, to_sq, promotion_piece};
    }
}
