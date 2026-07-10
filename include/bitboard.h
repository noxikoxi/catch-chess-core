#ifndef CHESS_CORE_BITBOARD_H
#define CHESS_CORE_BITBOARD_H

#include "types.h"

// Pext fallback implementation for compilers that
// do not support the pext instruction
inline U64 pext_fallback(U64 val, U64 mask) {
    U64 res = 0;
    for (U64 bb = 1; mask; mask &= mask - 1) {
        if (val & mask & -mask) {
            res |= bb;
        }
        bb <<= 1;
    }
    return res;
}

inline U64 stable_pext(U64 val, U64 mask) {
#if defined(__x86_64__) || defined(_M_X64)
    #include <immintrin.h>
    return _pext_u64(val, mask);
#else
    return pext_fallback(val, mask);
#endif
}

constexpr U64 COLS_MASKS[8] = {
    0x101010101010101,
    0x202020202020202,
    0x404040404040404,
    0x808080808080808,
    0x1010101010101010,
    0x2020202020202020,
    0x4040404040404040,
    0x8080808080808080,
};

constexpr U64 ROWS_MASKS[8] = {
    0xff,
    0xff00,
    0xff0000,
    0xff000000,
    0xff00000000,
    0xff0000000000,
    0xff000000000000,
    0xff00000000000000,
};

constexpr U64 NOT_A_COL = 0xfefefefefefefefe;
constexpr U64 NOT_H_COL = 0x7f7f7f7f7f7f7f7f;
constexpr U64 NOT_GH_COL = 0x3f3f3f3f3f3f3f3f;
constexpr U64 NOT_AB_COL = 0xfcfcfcfcfcfcfcfc;

extern U64 knight_attacks[64];
extern U64 king_attacks[64];
extern U64 pawn_attacks[2][64];
extern U64 rook_attacks[64][4096];
extern U64 bishop_attacks[64][512];

extern U64 rook_blockers_masks[64];
extern U64 bishop_blockers_masks[64];

void precompute_attack_tables();
void print_bitboard(U64 bitboard);

inline U64 get_rook_attacks(const int square, const U64 occupancy) {
    return rook_attacks[square][stable_pext(occupancy, rook_blockers_masks[square])];
}

inline U64 get_bishop_attacks(const int square, const U64 occupancy) {
    return bishop_attacks[square][stable_pext(occupancy, bishop_blockers_masks[square])];
}

inline U64 get_queen_attacks(const int square, const U64 occupancy) {
    return get_rook_attacks(square, occupancy) | get_bishop_attacks(square, occupancy);
}

inline U64 get_pawn_attacks(const U64 pawn_bitboard, const COLOR color) {
    U64 attacks = 0;
    if (color == WHITE) {
        attacks |= (pawn_bitboard << 7) & NOT_H_COL;
        attacks |= (pawn_bitboard << 9) & NOT_A_COL;
    }else {
        attacks |= (pawn_bitboard >> 7) & NOT_A_COL;
        attacks |= (pawn_bitboard >> 9) & NOT_H_COL;
    }
    return attacks;
}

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
    // returns the number of trailing 0-bits
    return __builtin_ctzll(bitboard);
}

inline int get_msb_index(const U64 bitboard) {
    // returns the number of leading 0-bits
    return 63 ^ __builtin_clzll(bitboard);
}

inline U64 mirror_bb(const U64 bitboard) {
    return __builtin_bswap64(bitboard);
}

inline void unset_lsb(U64& bitboard) {
    bitboard &= (bitboard - 1);
}
#endif // CHESS_CORE_BITBOARD_H