#include<iostream>
#include<position.h>
#include<bitboard.h>

int main() {
    Position p;

    p.add_piece(WHITE, KNIGHT, C2);
    p.add_piece(WHITE, KNIGHT, A1);
    p.add_piece(WHITE, KNIGHT, G1);
    p.print();

    precompute_attack_tables();

    print_bitboard(knight_attacks[A1]);
    print_bitboard(knight_attacks[H8]);

    print_bitboard(rook_attacks[A1][0]);
    print_bitboard(rook_attacks[A1][1]);
    print_bitboard(rook_attacks[A1][2]);

    return 0;
}