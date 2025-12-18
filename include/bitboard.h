#ifndef BITBOARD_H
#define BITBOARD_H

#include "types.h"

extern U64 knight_attacks[64];
extern U64 king_attacks[64];
extern U64 pawn_attacks[2][64];
extern U64 rook_attacks[64][4096];
extern U64 bishop_attacks[64][512];

void precompute_attack_tables();
void print_bitboard(U64 bitboard);

inline int get_row(const int square) { return square >> 3;} // square / 8
inline int get_col(const int square) { return square & 7;} // square % 8
inline int get_square(const int row, const int col) { return row * 8 + col;}
inline U64 get_bitboard(const int square) {return (1ULL << square);};

inline void set_bit(U64& bitboard, const int square) {
    bitboard |= (1ULL << square);
}

inline U64 get_bit(const U64 bitboard, const int square) {
    return bitboard & (1ULL << square);
}

inline void unset_bit(U64& bitboard, const int square) {
    bitboard &= ~(1ULL << square);
}

inline int count_bits(const U64 bitboard) {
    return __builtin_popcountll(bitboard);
}

inline int get_lsb_index(const U64 bitboard) {
    // returns the number of trailing 0-bits starting at lsb
    return __builtin_ctzll(bitboard);
}

inline void unset_lsb(U64& bitboard) {
    bitboard &= (bitboard - 1);
}
#endif // BITBOARD_H