#ifndef BITBOARD_H
#define BITBOARD_H

#include "types.h"

extern U64 knight_attacks[64];
extern U64 king_attacks[64];

void generate_all_attack_tables();
void print_bitboard(U64 bitboard);

inline void set_bit(U64& board, const int square) {
    board |= (1ULL << square);
}

inline U64 get_bit(U64 board, const int square) {
    return board & (1ULL << square);
}

inline void unset_bit(U64& board, const int square) {
    board &= ~(1ULL << square);
}

inline int get_lsb_index(const U64 board) {
    // returns the number of trailing 0-bits starting at lsb
    return __builtin_ctzll(board);
}

inline void unset_lsb(U64& board) {
    board &= (board - 1);
}
#endif // BITBOARD_H