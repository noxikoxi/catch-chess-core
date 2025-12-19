#include <iostream>
#include <iomanip>
#include <utils.h>
#include <board.h>
#include <bitboard.h>

using std::cout;

void Board::add_piece(const COLOR color, const PIECE_TYPE piece_type, const SQUARE square) {
    set_bit(piece_bitboards[color * 6 + piece_type], square);
    set_bit(occupied_bitboards[color], square);
    set_bit(occupied_bitboards[2], square);
}

U64 Board::get_attacks_by_color(const COLOR color) const {
    U64 attacks = 0;
    const int color_offset = color * 6;

    U64 knights = piece_bitboards[color_offset + KNIGHT];
    while (knights) {
        const int sq = get_lsb_index(knights);
        attacks |= knight_attacks[sq];
        unset_lsb(knights);
    }
    // Pawns
    attacks |= get_pawn_attacks(piece_bitboards[color_offset + PAWN], color);
    // King
    if (const U64 king = piece_bitboards[color_offset + KING]) attacks |= king_attacks[get_lsb_index(king)];

    // SLIDERS
    U64 rooks = piece_bitboards[color_offset + ROOK];
    while (rooks) {
        const int sq = get_lsb_index(rooks);
        attacks |= get_rook_attacks(sq, occupied_bitboards[BOTH]);
        unset_lsb(rooks);
    }
    U64 bishops = piece_bitboards[color_offset + BISHOP];
    while (bishops) {
        const int sq = get_lsb_index(bishops);
        attacks |= get_bishop_attacks(sq, occupied_bitboards[BOTH]);
        unset_lsb(bishops);
    }
    U64 queens = piece_bitboards[color_offset + QUEEN];
    while (queens) {
        const int sq = get_lsb_index(queens);
        attacks |= get_queen_attacks(sq, occupied_bitboards[BOTH]);
        unset_lsb(queens);
    }

    return attacks;
}

bool Board::is_square_attacked(const SQUARE square, const COLOR attacker) const {
    return (get_attacks_by_color(attacker) & get_bitboard(square));
}

void Board::print() const {
    auto piece_symbols = "PNBRQKpnbrqk";
    std::string board[64];
    for (auto& ch : board) ch = ' ';

    for (int i = 0; i < 12; ++i) {
        auto piece_bitboard = piece_bitboards[i];
        while (piece_bitboard) {
            const int square = get_lsb_index(piece_bitboard);
            unset_lsb(piece_bitboard);
            board[square] = piece_symbols[i];
        }
    }

    render_board([board](const int square){
        return board[square];
    });
}
