#ifndef POSITION_H
#define POSITION_H

#include <types.h>

class Board {
    // white -> first 6
    U64 piece_bitboards[12] = {};
public:
    // white, black, both
    U64 occupied_bitboards[3] = {};
    COLOR color_to_move = WHITE;
    int en_passant_square = NO_SQ;

    void add_piece(COLOR color, PIECE_TYPE piece_type, SQUARE square);
    void print() const;
    Board() = default;

    U64 get_attacks_by_color(COLOR color) const;
    bool is_square_attacked(SQUARE square, COLOR attacker) const;
    U64 get_piece_bitboard(const COLOR color, const PIECE_TYPE piece) const {
        return piece_bitboards[color * 6 + piece];
    }
};

#endif // POSITION_H