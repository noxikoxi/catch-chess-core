#include<board.h>
#include<bitboard.h>
#include <iostream>
#include <moves.h>

int main() {
    Board b;
    precompute_attack_tables();

    b.add_piece(WHITE, KNIGHT, C2);
    b.add_piece(WHITE, KNIGHT, E6);
    b.add_piece(WHITE, KNIGHT, G1);

    b.add_piece(BLACK, PAWN, B4);
    b.add_piece(BLACK, QUEEN, E4);
    b.print();

    const auto m = moves::create_move(C2, C3, moves::QUIET);
    std::cout << moves::get_to(m) << std::endl;

    print_bitboard(get_queen_attacks(E4, b.occupied_bitboards[2]));

    print_bitboard(knight_attacks[C2] | knight_attacks[E6] | knight_attacks[G1]);
    print_bitboard(b.get_attacks_by_color(WHITE));
    print_bitboard(b.get_attacks_by_color(BLACK));

    std::cout << moves::to_string(m) << std::endl;

    return 0;
}