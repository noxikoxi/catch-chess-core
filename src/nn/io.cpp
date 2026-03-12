#include "nn/io.h"
#include "types.h"
#include "bitboard.h"
#include "board.h"

namespace nn {
    constexpr std::array<std::pair<int, int>, 8> QUEEN_DIRECTIONS = {{
        {1, 0}, {-1, 0}, {0, 1},  {0, -1},  // N S E W
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}  // NE NW SE SW
    }};

    constexpr std::array<std::pair<int, int>, 8> KNIGHT_DELTAS = {{
        {2, 1}, {2, -1}, {-2, 1}, {-2, -1},
        {1, 2}, {1, -2}, {-1, 2}, {-1, -2}
    }};

    U16 move_encoding_lut[64][64][8];
    MoveParts index_to_move_parts[4672];

    inline void fill_table(float* table_ptr, U64 bb) {
        while (bb) {
            const auto sq = get_lsb_index(bb);
            table_ptr[sq] = 1.0f;
            unset_lsb(bb);
        }
    }

    torch::Tensor board_to_tensor(const Board& board) {
        const auto tensor = torch::zeros({1, 19, 8, 8}); // FP32 by default
        auto* current_table = tensor.data_ptr<float>();

        const bool flip = board.color_to_move == BLACK;

        const auto my_color = board.color_to_move;
        const auto enemy_color = static_cast<COLOR>(my_color ^ 1);

        // # Pieces (0 - 11)
        for (const auto color: {my_color, enemy_color}){
            for (int piece_type = 0; piece_type < 6; ++piece_type) {
                const U64 bb = board.get_piece_bitboard(color, static_cast<PIECE_TYPE>(piece_type));
                fill_table(current_table, flip ? mirror_bb(bb) : bb);
                current_table += 64;
            }
        }

        // Castlings (12-15)
        if (board.has_castling_rights<true>(my_color))  std::fill_n(current_table, 64, 1.0f);
        current_table += 64;
        if (board.has_castling_rights<false>(my_color)) std::fill_n(current_table, 64, 1.0f);
        current_table += 64;
        if (board.has_castling_rights<true>(enemy_color)) std::fill_n(current_table, 64, 1.0f);
        current_table += 64;
        if (board.has_castling_rights<false>(enemy_color)) std::fill_n(current_table, 64, 1.0f);
        current_table += 64;

        // En Passant (16)
        if (int ep_sq = board.en_passant_square; ep_sq != -1) {
            if (flip) ep_sq = ep_sq ^ 56;
            current_table[ep_sq] = 1.0f;
        }
        current_table += 64;

        // Halfmove clock (16)
        constexpr U8 max_hm = 100;
        const float hm = static_cast<float>(std::min(board.get_moves_without_capture(), max_hm)) / 100.0f;
        std::fill_n(current_table, 64, hm);
        current_table += 64;

        // Repetitions (18)
        if (board.is_repetition(2)) {
            std::fill_n(current_table, 64, 1.0f);
        }

        return tensor.to(torch::kBFloat16);
    }

    U16 calculate_move_index(const int from, const int to, const int piece) {
        const int dr = (to / 8) - (from / 8);
        const int dc = (to % 8) - (from % 8);

        // Under-promotions
        if (piece != NO_PIECE and piece != QUEEN) {
            int promo_idx = -1;
            switch (piece) {
                case KNIGHT: promo_idx = 0; break;
                case BISHOP: promo_idx = 1; break;
                case ROOK: promo_idx = 2; break;
                default: break;
            }
            if (promo_idx != -1){
                const auto direction = dc + 1; // 0 - left, 1 - center, 2 - right
                return from * 73 + 64 + (promo_idx * 3) + direction;
            }

            return 0; // invalid move
        }
        // Knight moves
        for (int i = 0; i < 8; ++i) {
            const auto& [ddr, ddc] = KNIGHT_DELTAS[i];
            if (dr == ddr && dc == ddc) {
                return from * 73 + 56 + i;
            }
        }

        // Queen moves and promotion
        for (int dir_idx=0; dir_idx < 8; ++dir_idx) {
            const auto& [ddr, ddc] = QUEEN_DIRECTIONS[dir_idx];
            for (int dist = 1; dist < 8; ++dist) {
                if (dr == ddr * dist && dc == ddc * dist) {
                    const auto move_idx = dir_idx * 7 + (dist-1);
                    return from * 73 + move_idx;
                }
            }
        }
        return 0; // Invalid move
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

    void init_move_encoding_lut() {
        // Initialize everything with invalid marker
        for (auto & f : move_encoding_lut) {
            for (auto & t : f) {
                for (U16 & p : t) {
                    p = 0;
                }
            }
        }

        // Populate valid spatial moves
        for (int from = 0; from < 64; ++from) {
            for (int to = 0; to < 64; ++to) {
                for (int promo_piece = 0; promo_piece < 8; ++promo_piece) {
                    // Try to calculate index. If valid, store it.
                    if (const U16 idx = calculate_move_index(from, to, promo_piece); idx != 0) {
                        move_encoding_lut[from][to][promo_piece] = idx;
                    }
                }
            }
        }
        std::cout << "Spatial Move LUT initialized." << std::endl;
    }

    void init_reverse_lut() {
        for (int f = 0; f < 64; ++f)
            for (int t = 0; t < 64; ++t)
                for (int p = 0; p < 8; ++p) {
                    if (const int idx = move_encoding_lut[f][t][p]; idx >= 0 && idx < 4672) {
                        index_to_move_parts[idx] = {f, t, p};
                    }
                }
    }

    MoveParts process_move(const int value) {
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
