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

    inline void fill_table(float* table_ptr, U64 bb) {
        while (bb) {
            const auto sq = get_lsb_index(bb);
            table_ptr[sq] = 1.0f;
            unset_lsb(bb);
        }
    }

    torch::Tensor board_to_tensor(const Board& board) {
        const auto tensor = torch::zeros({1, 20, 8, 8}); // FP32 by default
        auto* data = tensor.data_ptr<float>();

        // Mirror board if black turn
        const bool flip = board.color_to_move == BLACK;

        const COLOR me  = flip ? BLACK : WHITE;
        const COLOR opp = flip ? WHITE : BLACK;

        // # Pieces (0 - 11)
        for (const auto color: {me, opp}){
            for (int piece_type = 0; piece_type < 6; ++piece_type) {
                const U64 bb = board.get_piece_bitboard(color, static_cast<PIECE_TYPE>(piece_type));
                fill_table(data, flip ? mirror_bb(bb) : bb);
                data += 64;
            }
        }

        // Castling (12-15)
        if (board.has_castling_rights<true>(me))
            std::fill_n(data, 64, 1.0f);
        if (board.has_castling_rights<false>(me))
            std::fill_n(data + 64, 64, 1.0f);
        if (board.has_castling_rights<true>(opp))
            std::fill_n(data + 128, 64, 1.0f);
        if (board.has_castling_rights<false>(opp))
            std::fill_n(data + 192, 64, 1.0f);
        data += 256;
        // En Passant (16)
        if (int ep_sq = board.en_passant_square; ep_sq != -1) {
            if (flip) ep_sq = ep_sq ^ 56;
            data[ep_sq] = 1.0f;
        }
        data += 64;

        // Halfmove clock (17) + Fullmove clock (18)
        constexpr U8 max_hm = 100;
        constexpr uint max_fm = 200;
        const float hm = static_cast<float>(std::min(board.get_moves_without_capture(), max_hm)) / 100.0f;
        std::fill_n(data, 64, hm);
        data += 64;
        const float fm = static_cast<float>(std::min(board.get_fullmove_number(), max_fm)) / 200.0f;
        std::fill_n(data, 64, fm);
        data += 64;

        // Repetitions (19)
        if (board.is_repetition(2)) {
            std::fill_n(data, 64, 1.0f);
        }
        return tensor.to(torch::kBFloat16);
    }

    U16 get_net_move_index_73(const moves::Move move) {
        const auto from = moves::get_from(move);
        const auto to = moves::get_to(move);
        const auto piece = moves::get_promoted_piece(moves::get_flag(move));

        const int dr = (from / 8) - (to / 8);
        const int dc = (from % 8) - (to % 8);

        // Under-promotions
        if (piece != NO_PIECE and piece != QUEEN) {
            int promo_idx;
            switch (piece) {
                case KNIGHT: promo_idx = 0; break;
                case BISHOP: promo_idx = 1; break;
                case ROOK: promo_idx = 2; break;
                default: throw std::runtime_error("Invalid promotion piece");
            }

            const auto direction = dc + 1; // 0 - left, 1 - center, 2 - right
            return from * 73 + 64 + (promo_idx * 3) + direction;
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
        throw std::runtime_error("Cannot encode move: " + std::to_string(move));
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


    std::tuple<int, int, int> process_move(const int value) {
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

    std::tuple<int, int, int> process_move_73(const int value) {
        const int from_sq = value / 73;
        const int plane = value % 73;

        // Queen-style moves (0-55): 8 directions × 7 distances
        if (plane < 56) {
            const int dir_idx = plane / 7;
            const int dist = plane % 7 + 1;
            const auto [dr, dc] = QUEEN_DIRECTIONS[dir_idx];
            const int from_row = from_sq / 8;
            const int from_col = from_sq % 8;
            const int to_sq = (from_row + dr * dist) * 8 + (from_col + dc * dist);
            return {from_sq, to_sq, QUEEN}; // QUEEN = no promotion or queen promo
        }

        // Knight moves (56-63)
        if (plane < 64) {
            const auto [dr, dc] = KNIGHT_DELTAS[plane - 56];
            const int from_row = from_sq / 8;
            const int from_col = from_sq % 8;
            const int to_sq = (from_row + dr) * 8 + (from_col + dc);
            return {from_sq, to_sq, NO_PIECE};
        }

        // Underpromotions (64-72): 3 pieces × 3 directions
        const int promo_idx = (plane - 64) / 3;
        const int direction = (plane - 64) % 3; // 0=left, 1=center, 2=right
        constexpr std::array PROMOS = {KNIGHT, BISHOP, ROOK};
        const int to_sq = (from_sq + 8) + (direction - 1); // +8 = one rank up, direction offset
        return {from_sq, to_sq, PROMOS[promo_idx]};
    }
}
