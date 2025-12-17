#ifndef BITBOARD_H
#define BITBOARD_H

#include "types.h"

void generate_knight_attacks();

inline void set_bit(U64 &board, const int square) {
    board |= (1ULL << square);
}

inline U64 get_bit(U64 board, const int square) {
    return board & (1ULL << square);
}

inline void pop_bit(U64 &board, const int square) {
    board &= ~(1ULL << square);
}

inline int get_ls1b_index(const U64 board) {
    // returns the number of trailing 0-bits starting at lsb
    return __builtin_ctzll(board);
}
#endif // BITBOARD_H