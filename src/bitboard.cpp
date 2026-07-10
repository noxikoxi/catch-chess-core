#include "bitboard.h"
#include "types.h"
#include "utils.h"

alignas(64) U64 knight_attacks[64];
alignas(64) U64 king_attacks[64];
alignas(64) U64 pawn_attacks[2][64];
alignas(64) U64 rook_attacks[64][4096];
alignas(64) U64 bishop_attacks[64][512];

alignas(64) U64 rook_blockers_masks[64];
alignas(64) U64 bishop_blockers_masks[64];

inline int get_row(const int square) { return square >> 3;} // square / 8
inline int get_col(const int square) { return square & 7;} // square % 8
inline int get_square(const int row, const int col) { return row * 8 + col;}

// Generates possible blockers for a bishop on a specific square
void generate_bishop_blockers_masks() {
    for (int sq=0; sq<64; ++sq) {
        U64 blockers = 0;
        int r, c;
        const int b_r = get_row(sq);
        const int b_c = get_col(sq);

        // TOP-LEFT
        for (r = b_r + 1, c = b_c-1; r <= 6 && c >= 1; ++r, --c) {
            set_bit(blockers, get_square(r, c));
        }
        // TOP-RIGHT
        for (r = b_r + 1, c = b_c+1; r <= 6 && c <= 6; ++r, ++c) {
            set_bit(blockers, get_square(r, c));
        }
        // BOTTOM-LEFT
        for (r = b_r - 1, c = b_c-1; r >= 1 && c >= 1; --r, --c) {
            set_bit(blockers, get_square(r, c));
        }
        // BOTTOM-RIGHT
        for (r = b_r - 1, c = b_c+1; r >= 1 && c <= 6; --r, ++c) {
            set_bit(blockers, get_square(r, c));
        }
        bishop_blockers_masks[sq] = blockers;
    }
}

// Generates possible blockers for a rook on a specific square
void generate_rook_blockers_masks() {
    for (int sq=0; sq<64; ++sq) {
        U64 blockers = 0;
        int r, c;
        const int rook_row = get_row(sq);
        const int rook_col = get_col(sq);

        // TOP
        for (r = rook_row + 1; r <= 6; ++r) set_bit(blockers, get_square(r, rook_col));
        // BOTTOM
        for (r = rook_row - 1; r >= 1; --r) set_bit(blockers, get_square(r, rook_col));
        // LEFT
        for (c = rook_col - 1; c >= 1; --c) set_bit(blockers, get_square(rook_row, c));
        // RIGHT
        for (c = rook_col + 1; c <= 6; ++c) set_bit(blockers, get_square(rook_row, c));

        rook_blockers_masks[sq] = blockers;
    }
}

// Sets selected fields to 1 according to combination
U64 set_occupancy(const unsigned int combination, const int bits_in_mask, U64 mask) {
    U64 occupancy = 0;
    for (int bit=0; bit < bits_in_mask; ++bit) {
        const int lsb = get_lsb_index(mask);
        unset_lsb(mask); // Required to find next lsb

        if (combination & (1 << bit)) {
            occupancy |= (1ULL << lsb);
        }
    }
    return occupancy;
}

// Generates rook attack according to blockers
U64 generate_rook_attacks(const U64 blockers, const int square) {
    U64 attacks = 0;
    int r, c;
    const int rook_row = get_row(square);
    const int rook_col = get_col(square);

    // TOP
    for (r = rook_row + 1; r <= 7; ++r) {
        const auto sq = get_square(r, rook_col);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }
    // BOTTOM
    for (r = rook_row - 1; r >= 0; --r){
        const auto sq = get_square(r, rook_col);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }
    // LEFT
    for (c = rook_col - 1; c >= 0; --c){
        const auto sq = get_square(rook_row, c);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }
    // RIGHT
    for (c = rook_col + 1; c <= 7; ++c){
        const auto sq = get_square(rook_row, c);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }

    return attacks;
}

// Generates bishop attack according to blockers
U64 generate_bishop_attacks(const U64 blockers, const int square) {
    U64 attacks = 0;
    int r, c;
    const int b_r = get_row(square);
    const int b_c = get_col(square);

    // TOP-LEFT
    for (r = b_r + 1, c = b_c-1; r <= 7 && c >= 0; ++r, --c) {
        const auto sq = get_square(r, c);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }
    // TOP-RIGHT
    for (r = b_r + 1, c = b_c+1; r <= 7 && c <= 7; ++r, ++c) {
        const auto sq = get_square(r, c);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }
    // BOTTOM-LEFT
    for (r = b_r - 1, c = b_c-1; r >= 0 && c >= 0; --r, --c) {
        const auto sq = get_square(r, c);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }
    // BOTTOM-RIGHT
    for (r = b_r - 1, c = b_c+1; r >= 0 && c <= 7; --r, ++c) {
        const auto sq = get_square(r, c);
        set_bit(attacks, sq);
        if (get_bit(blockers, sq)) break;
    }

    return attacks;
}

void precompute_rook_attacks_table(const int square) {
    const U64 blockers = rook_blockers_masks[square];
    const int bit_count = count_bits(blockers);
    const unsigned int combinations = (1 << bit_count); // Max value: 2^12=4096

    for (unsigned int comb_value = 0; comb_value < combinations; ++comb_value) {
        const U64 occupancy = set_occupancy(comb_value, bit_count, blockers);
        const U64 idx = stable_pext(occupancy, blockers);
        rook_attacks[square][idx] = generate_rook_attacks(occupancy, square) ;
    }
}

void precompute_bishop_attacks_table(const int square) {
    const U64 blockers = bishop_blockers_masks[square];
    const int bit_count = count_bits(blockers);
    const unsigned int combinations = (1 << bit_count); // Max value: 2^9=512

    for (unsigned int comb_value = 0; comb_value < combinations; ++comb_value) {
        const U64 occupancy = set_occupancy(comb_value, bit_count, blockers);
        const U64 idx = stable_pext(occupancy, blockers);
        bishop_attacks[square][idx] = generate_bishop_attacks(occupancy, square) ;
    }
}

void precompute_pawn_attacks_table(const int square) {
    U64 attacks_white = 0;
    U64 attacks_black = 0;
    const U64 bitboard = get_bitboard(square);

    attacks_white |= (bitboard << 7) & NOT_H_COL;
    attacks_white |= (bitboard << 9) & NOT_A_COL;

    attacks_black |= (bitboard >> 7) & NOT_A_COL;
    attacks_black |= (bitboard >> 9) & NOT_H_COL;

    pawn_attacks[WHITE][square] = attacks_white;
    pawn_attacks[BLACK][square] = attacks_black;
}

void precompute_king_attacks_table(const int square) {
    U64 attacks = 0;
    const U64 bitboard = get_bitboard(square);

    attacks |= (bitboard  << 8); // UP
    attacks |= (bitboard  >> 8); // DOWN

    attacks |= (bitboard  << 1) & NOT_A_COL; // LEFT
    attacks |= (bitboard  >> 1) & NOT_H_COL; // RIGHT

    attacks |= (bitboard  >> 9) & NOT_H_COL; // BOTTOM-LEFT
    attacks |= (bitboard  >> 7) & NOT_A_COL; // BOTTOM-RIGHT
    attacks |= (bitboard  << 7) & NOT_H_COL; // TOP-LEFT
    attacks |= (bitboard  << 9) & NOT_A_COL; // TOP-RIGHT

    king_attacks[square] = attacks;
}

void precompute_knight_attacks_table(const int square) {
    U64 attacks = 0;
    const U64 bitboard = get_bitboard(square);
    // TOP
    attacks |= (bitboard  << 17) & NOT_A_COL; // 2 UP 1 RIGHT
    attacks |= (bitboard  << 15) & NOT_H_COL; // 2 UP 1 LEFT
    attacks |= (bitboard  << 10) & NOT_AB_COL; // 1 UP 2 RIGHT
    attacks |= (bitboard  << 6) & NOT_GH_COL; // 1 UP 2 LEFT

    // BOTTOM
    attacks |= (bitboard  >> 17) & NOT_H_COL; // 2 DOWN 1 LEFT
    attacks |= (bitboard  >> 15) & NOT_A_COL; // 2 DOWN 1 RIGHT
    attacks |= (bitboard  >> 10) & NOT_GH_COL; // 1 DOWN 2 LEFT
    attacks |= (bitboard  >> 6) & NOT_AB_COL; // 1 DOWN 2 RIGHT

    knight_attacks[square] = attacks;
}

void precompute_attack_tables() {
    generate_bishop_blockers_masks();
    generate_rook_blockers_masks();
    for (int sq = 0; sq < 64; sq++) {
        precompute_king_attacks_table(sq);
        precompute_knight_attacks_table(sq);
        precompute_pawn_attacks_table(sq);
        precompute_rook_attacks_table(sq);
        precompute_bishop_attacks_table(sq);
    }
}

void print_bitboard(U64 bitboard) {
    render_board([bitboard](const int square) {
        return (bitboard & (1ULL << square)) ? "X" : " ";
    });
}