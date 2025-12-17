#include <iostream>
#include <iomanip>
#include <utils.h>
#include <position.h>
#include <bitboard.h>

using std::cout;

void Position::add_piece(COLOR color, PIECE_TYPE piece_type, SQUARE square) {
    set_bit(piece_bitboards[color * 6 + piece_type], square);
    set_bit(occupied_bitboards[color], square);
    set_bit(occupied_bitboards[2], square);
}

void Position::print() const {
    auto piece_symbols = "PNBRQKpnbrqk";
    std::string board[64];
    for (auto & ch : board) ch = ' ';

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
