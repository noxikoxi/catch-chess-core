#include <iostream>
#include "moves.h"
#include "bitboard.h"
#include "board.h"
#include "utils.h"

namespace moves {
    inline Move moveList[256];
    inline int moveCount = 0;

    constexpr U64 ROW_3 = 0xff0000;
    constexpr U64 ROW_6 = 0xff0000000000;

    constexpr short PAWN_PUSH[2] = {8, -8};
    constexpr short PAWN_LEFT_SQ[2] = {7, -9};
    constexpr short PAWN_RIGHT_SQ[2] = {9, -7};
    constexpr U64 PROMOTION_ROW[2] = {0xff000000000000, 0xff00};

    inline void process_attacks(U64 attacks, const U64 enemy_pieces, const int from, MoveList& list, const bool q_search = false) {
        while (attacks) {
            const int to = get_lsb_index(attacks);
            unset_lsb(attacks);
            // 0 -> QUIET, 1 -> CAPTURE
            const auto move_flag = static_cast<MoveFlag>((enemy_pieces >> to) & 1);
            if (q_search && move_flag == QUIET) continue;
            list.add(create_move(from, to, move_flag));

        }
    }

    template<PIECE_TYPE T, bool Q_SEARCH>
    void generate_piece_moves(const Board& board, MoveList& list, const COLOR color) {
        U64 pieces = board.get_piece_bitboard(color, T);
        const U64 enemy_pieces = board.occupied_bitboards[color ^ 1];
        const U64 own_pieces = board.occupied_bitboards[color];
        const U64 all_pieces = board.occupied_bitboards[BOTH];

        while (pieces) {
            const int from = get_lsb_index(pieces);
            unset_lsb(pieces);
            U64 attacks = 0;
            if constexpr (T == KNIGHT) {
                attacks = knight_attacks[from];
            } else if constexpr (T == KING) {
                attacks = king_attacks[from];
            } else if constexpr (T == ROOK) {
                attacks = get_rook_attacks(from, all_pieces);
            } else if constexpr (T == BISHOP) {
                attacks = get_bishop_attacks(from, all_pieces);
            } else if constexpr (T == QUEEN) {
                attacks = get_queen_attacks(from, all_pieces);
            }
            process_attacks(attacks & ~own_pieces, enemy_pieces, from, list, Q_SEARCH);
        }
    }

    void generate_pawn_moves(const Board& board, MoveList& list, const COLOR color, const bool only_captures = false) {
        const U64 pawns = board.get_piece_bitboard(color, PAWN);
        const U64 enemy_pieces = board.occupied_bitboards[color ^ 1];
        const U64 empty = ~board.occupied_bitboards[BOTH];

        const int Push = PAWN_PUSH[color];
        const int Left = PAWN_LEFT_SQ[color];
        const int Right = PAWN_RIGHT_SQ[color];
        const U64 PromotionRow = PROMOTION_ROW[color];

        U64 pawns_left_sq;
        U64 pawns_right_sq;
        if (color == WHITE) {
            pawns_left_sq= (pawns << 7) & NOT_H_COL;
            pawns_right_sq = (pawns << 9) & NOT_A_COL;
        } else {
            pawns_left_sq = (pawns >> 9) & NOT_H_COL;
            pawns_right_sq = (pawns >> 7) & NOT_A_COL;
        }

        // Captures (Left & Right)
        auto process_captures = [&](U64 targets, const int shift) {
            while (targets) {
                const int to = get_lsb_index(targets);
                if (const int from = to - shift; (1ULL << from) & PromotionRow) {
                    list.add(create_move(from, to, PC_QUEEN));
                    list.add(create_move(from, to, PC_ROOK));
                    list.add(create_move(from, to, PC_BISHOP));
                    list.add(create_move(from, to, PC_KNIGHT));
                } else {
                    list.add(create_move(from, to, CAPTURE));
                }
                unset_lsb(targets);
            }
        };

        process_captures(pawns_left_sq & enemy_pieces, Left);
        process_captures(pawns_right_sq & enemy_pieces, Right);

        // En-passant
        if (board.en_passant_square != NO_SQ) {
            const U64 target = 1ULL << board.en_passant_square;
            U64 left_ep = pawns_left_sq & target;
            U64 right_ep = pawns_right_sq & target;

            while (left_ep) {
                const int to = get_lsb_index(left_ep);
                list.add(create_move(to - Left, to, EN_PASSANT));
                unset_lsb(left_ep);
            }
            while (right_ep) {
                const int to = get_lsb_index(right_ep);
                list.add(create_move(to - Right, to, EN_PASSANT));
                unset_lsb(right_ep);
            }
        }


        U64 single_push = (color == WHITE) ? (pawns << 8) & empty : (pawns >> 8) & empty;
        U64 double_push = 0;
        if (!only_captures) {
            double_push = (color == WHITE) ? ((single_push & ROW_3) << 8) & empty
                                           : ((single_push & ROW_6) >> 8) & empty;
        }

        // Single pushes
        while (single_push) {
            const int to = get_lsb_index(single_push);
            const int from = to - Push;
            const bool is_promo = (1ULL << from) & PromotionRow;

            if (!only_captures || is_promo) {
                // Promotions
                if (is_promo) {
                    list.add(create_move(from, to, PROMOTION_QUEEN));
                    list.add(create_move(from, to, PROMOTION_ROOK));
                    list.add(create_move(from, to, PROMOTION_BISHOP));
                    list.add(create_move(from, to, PROMOTION_KNIGHT));
                } else {
                    list.add(create_move(from, to, QUIET));
                }
            }
            unset_lsb(single_push);
        }

        // Double pushes
        while (double_push) {
            const int to = get_lsb_index(double_push);
            list.add(create_move(to - 2 * Push, to, QUIET));
            unset_lsb(double_push);
        }
    }

    void generate_castling(const Board& board, MoveList& list, const COLOR color) {
        const auto castling_rights = board.get_possible_castling();
        if (not castling_rights) return;

        const U64 occupied = board.occupied_bitboards[BOTH];

        if (color == WHITE) {
            const bool can_oo  = (castling_rights & WHITE_OO)  && !(occupied & 0x60ULL);
            const bool can_ooo = (castling_rights & WHITE_OO0) && !(occupied & 0xEULL);
            if (!can_oo && !can_ooo) return;
            if (board.is_square_attacked(E1, BLACK)) return;

            // (White OO)
            if (can_oo && !board.is_square_attacked(F1, BLACK) && !board.is_square_attacked(G1, BLACK)) {
                list.add(create_move(E1, G1, KING_CASTLE));
            }

            // (White OOO)
            if (can_ooo && !board.is_square_attacked(D1, BLACK) && !board.is_square_attacked(C1, BLACK)) {
                list.add(create_move(E1, C1, QUEEN_CASTLE));
            }
        } else {
            const bool can_oo  = (castling_rights & BLACK_OO)  && !(occupied & 0x6000000000000000ULL);
            const bool can_ooo = (castling_rights & BLACK_OO0) && !(occupied & 0x0E00000000000000ULL);
            if (!can_oo && !can_ooo) return;
            if (board.is_square_attacked(E8, WHITE)) return;

            // (Black OO)
            if (can_oo && !board.is_square_attacked(F8, WHITE) && !board.is_square_attacked(G8, WHITE)) {
                list.add(create_move(E8, G8, KING_CASTLE));
            }

            // (Black OOO)
            if (can_ooo && !board.is_square_attacked(C8, WHITE) && !board.is_square_attacked(D8, WHITE)) {
                list.add(create_move(E8, C8, moves::QUEEN_CASTLE));
            }
        }
    }

    void generate_moves(const Board& board, MoveList& list) {
        list.moves_count = 0;
        const COLOR player = board.color_to_move;
        generate_pawn_moves(board, list, player);
        generate_piece_moves<KNIGHT, false>(board, list, player);
        generate_piece_moves<QUEEN, false>(board, list, player);
        generate_castling(board, list, player);
        generate_piece_moves<BISHOP, false>(board, list, player);
        generate_piece_moves<ROOK, false>(board, list, player);
        generate_piece_moves<KING, false>(board, list, player);
    }

    void generate_moves_qsearch(const Board& board, MoveList& list) {
        list.moves_count = 0;
        const COLOR player = board.color_to_move;
        generate_pawn_moves(board, list, player, true);
        generate_piece_moves<KNIGHT, true>(board, list, player);
        generate_piece_moves<QUEEN, true>(board, list, player);
        generate_piece_moves<BISHOP, true>(board, list, player);
        generate_piece_moves<ROOK, true>(board, list, player);
        generate_piece_moves<KING, true>(board, list, player);
    }

    void generate_legal_moves(Board& board, MoveList& list, const bool qsearch) {
        if (qsearch) {
            generate_moves_qsearch(board, list);
        }else {
            generate_moves(board, list);
        }
        int write_idx = 0;
        const auto enemy_color = static_cast<COLOR>(board.color_to_move ^ 1);
        const auto color = board.color_to_move;

        // Iterate through each move and remove if king is in check
        for (int read_idx = 0; read_idx < list.size(); ++read_idx) {
            const Move m = list.moves[read_idx];

            board.make_move(m);
            if (!board.is_square_attacked(board.king_sq[color], enemy_color)) {
                list.moves[write_idx++] = m;
            }
            board.unmake_move(m);
        }
        list.moves_count = write_idx;
    }

    Move mirror_move(const Move move) {
        const auto from = get_from(move) ^ 56;
        const auto to= get_to(move) ^ 56;
        const auto flag = get_flag(move);
        return create_move(from, to, flag);
    }

    Move parse_string_to_move(Board &b, const std::string& move_str) {
        MoveList list;
        generate_legal_moves(b, list);

        for (auto &m : list) {
            if (to_string(m, true) == move_str) return m;
        }

        return 0; // Illegal move
    }

    void MoveList::print() const {
        std::cout << "Moves: [" << moves_count <<  "] (";
        bool first = true;
        for (const auto move : *this) {
            if (!first) std::cout << ", ";
            std::cout << to_string(move);
            first = false;
        }
        std::cout << ")\n";
    }

    std::string to_string(const Move move, const bool uci) {
        if (move == 0) return "0000";
        std::string str;
        const auto from = get_from(move);
        const auto to = get_to(move);
        const auto flag = get_flag(move);

        str += sq_to_str(from);
        if (!uci) {
            if ((flag == CAPTURE) || (flag == EN_PASSANT) || (flag >= PC_KNIGHT)) {
                str += "x";
            }
        }
        str += sq_to_str(to);
        switch (flag) {
            case PROMOTION_KNIGHT: case PC_KNIGHT: str += "n"; break;
            case PROMOTION_BISHOP: case PC_BISHOP: str += "b"; break;
            case PROMOTION_ROOK:   case PC_ROOK:   str += "r"; break;
            case PROMOTION_QUEEN:  case PC_QUEEN:  str += "q"; break;
            default: break;
        }

        return str;
    }
}