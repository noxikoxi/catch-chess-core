#include <types.h>
#include <utils.h>

U64 knight_attacks[64];
U64 king_attacks[64];

constexpr U64 NOT_A_COL = 0xfefefefefefefefe;
constexpr U64 NOT_H_COL = 0x7f7f7f7f7f7f7f7f;
constexpr U64 NOT_GH_COL = 0x3f3f3f3f3f3f3f3f;
constexpr U64 NOT_AB_COL = 0xfcfcfcfcfcfcfcfc;

void generate_king_attacks(const int square, U64 bitboard) {
    U64 attacks = 0;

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

void generate_knight_attacks(const int square, U64 bitboard) {
    U64 attacks = 0;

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

void generate_all_attack_tables() {
    for (int sq = 0; sq < 64; sq++) {
        const U64 bitboard = (1ULL << sq);

        generate_king_attacks(sq, bitboard);
        generate_knight_attacks(sq, bitboard);
    }
}

void print_bitboard(U64 bitboard) {
    render_board([bitboard](const int square) {
        return (bitboard & (1ULL << square)) ? "X" : " ";
    });
}