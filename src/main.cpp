#include<iostream>
#include<position.h>
#include<bitboard.h>

int main() {
    Position p;

    p.add_piece(WHITE, KNIGHT, C2);
    p.add_piece(WHITE, KNIGHT, A1);
    p.add_piece(WHITE, KNIGHT, G1);
    p.print();

    generate_all_attack_tables();

    print_bitboard(knight_attacks[A1]);
    print_bitboard(knight_attacks[H8]);
    return 0;
}