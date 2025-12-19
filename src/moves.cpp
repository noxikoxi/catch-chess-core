#include <iostream>
#include "moves.h"
#include "bitboard.h"

namespace moves {
    inline Move moveList[256];
    inline int moveCount = 0;

    inline void process_attacks(U64 attacks, const U64 enemy_pieces, const int from, MoveList& list) {
        while (attacks) {
            const int to = get_lsb_index(attacks);
            unset_lsb(attacks);
            // 0 -> QUIET, 1 -> CAPTURE
            const auto move_flag = static_cast<MoveFlag>((enemy_pieces >> to) & 1);
            list.add(create_move(from, to, move_flag));
        }
    }

    void generate_sliders_moves(const Board& board, MoveList& list, const COLOR color) {
        U64 rooks = board.get_piece_bitboard(color,ROOK);
        U64 bishops = board.get_piece_bitboard(color,BISHOP);
        U64 queens = board.get_piece_bitboard(color,QUEEN);
        const U64 enemy_pieces = board.occupied_bitboards[color ^ 1];

        // ROOKS
        while (rooks) {
            const int from = get_lsb_index(rooks);
            unset_lsb(rooks);
            U64 attacks = get_rook_attacks(from, board.occupied_bitboards[BOTH]);
            attacks &= ~board.occupied_bitboards[color];
            process_attacks(attacks, enemy_pieces, from, list);
        }
        // BISHOPS
        while (bishops) {
            const int from = get_lsb_index(bishops);
            unset_lsb(bishops);
            U64 attacks = get_bishop_attacks(from, board.occupied_bitboards[BOTH]);
            attacks &= ~board.occupied_bitboards[color];
            process_attacks(attacks, enemy_pieces, from, list);
        }
        // QUEENS
        while (queens) {
            const int from = get_lsb_index(queens);
            unset_lsb(queens);
            U64 attacks = get_queen_attacks(from, board.occupied_bitboards[BOTH]);
            attacks &= ~board.occupied_bitboards[color];
            process_attacks(attacks, enemy_pieces, from, list);
        }
    }

    void generate_knight_moves(const Board& board, MoveList& list, const COLOR color) {
        U64 knights = board.get_piece_bitboard(color, KNIGHT);
        const U64 enemy_pieces = board.occupied_bitboards[color ^ 1];
        while (knights) {
            const int from = get_lsb_index(knights);
            unset_lsb(knights);
            const U64 attacks = knight_attacks[from] & ~board.occupied_bitboards[color];
            process_attacks(attacks, enemy_pieces, from, list);
        }
    }

    void generate_king_moves(const Board& board, MoveList& list, const COLOR color) {
        const U64 king = board.get_piece_bitboard(color, KING);
        const U64 enemy_pieces = board.occupied_bitboards[color ^ 1];
        const int from = get_lsb_index(king);
        const U64 attacks = king_attacks[from] & ~board.occupied_bitboards[color];
        process_attacks(attacks, enemy_pieces, from, list);
    }

    void generate_moves(const Board& board, MoveList& list) {
        moveCount = 0;
        const COLOR player = board.color_to_move;

        // generate_pawn_moves(board, list);
        generate_knight_moves(board, list, player);
        generate_sliders_moves(board, list, player);
        generate_king_moves(board, list, player);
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

        str += static_cast<char>('a' + (from % 8));
        str += static_cast<char>('1' + (from / 8));
        if (!uci) {
            if ((flag == CAPTURE) || (flag == EN_PASSANT) || (flag >= PC_KNIGHT)) {
                str += "x";
            }
        }
        str += static_cast<char>('a' + (to % 8));
        str += static_cast<char>('1' + (to / 8));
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
