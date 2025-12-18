#include<iostream>
#include<position.h>
#include<bitboard.h>

int main() {
    Position p;
    precompute_attack_tables();

    p.add_piece(WHITE, KNIGHT, C2);
    p.add_piece(WHITE, KNIGHT, E6);
    p.add_piece(WHITE, KNIGHT, G1);
    p.add_piece(BLACK, QUEEN, E4);
    p.print();
    print_bitboard(get_queen_attacks(E4, p.occupied_bitboards[2]));

    return 0;
}