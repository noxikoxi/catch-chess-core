#ifndef POSITION_H
#define POSITION_H

#include "types.h"

class Position {
public:
    // white -> first 6
    U64 piece_bitboards[12] = {};
    // white, black, both
    U64 occupied_bitboards[3] = {};

    void add_piece(COLOR color, PIECE_TYPE piece_type, Square square);
    void print() const;
    Position() = default;
};

#endif // POSITION_H