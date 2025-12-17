#include <iostream>
#include <iomanip>
#include "position.h"
#include "bitboard.h"

using std::cout;

void Position::add_piece(COLOR color, PIECE_TYPE piece_type, Square square) {
    set_bit(piece_bitboards[color * 6 + piece_type], square);
    set_bit(occupied_bitboards[color], square);
    set_bit(occupied_bitboards[2], square);
}

void Position::print() const {
    const std::string board_top    = "┌───┬───┬───┬───┬───┬───┬───┬───┐";
    const std::string board_middle = "├───┼───┼───┼───┼───┼───┼───┼───┤";
    const std::string board_bottom = "└───┴───┴───┴───┴───┴───┴───┴───┘";
    auto piece_symbols = "PNBRQKpnbrqk";
    char board[64];
    for (char & ch : board) ch = ' ';

    cout << "\n  Bitboards values: \n  ";
    for (int i = 0; i < 12; ++i) {
        cout << piece_bitboards[i] << " ";
        auto piece_bitboard = piece_bitboards[i];
        while (piece_bitboard) {
            const int square = get_ls1b_index(piece_bitboard);
            pop_bit(piece_bitboard, square);
            board[square] = piece_symbols[i];
        }
    }

    cout << "\n  Current Board:\n";
    cout << "\n  " << board_top<< " \n";

    for (int row = 7; row >= 0; --row) {
        cout << row + 1 <<  " │";
        for (int col = 0; col < 8; ++col) {
            cout << " " << board[row * 8 + col] << " │";
        }
        if (row > 0) cout << "\n  " << board_middle;
        cout << "\n";
    }
    cout << "  " << board_bottom << " \n";
    cout << "    a   b   c   d   e   f   g   h\n\n";
}
