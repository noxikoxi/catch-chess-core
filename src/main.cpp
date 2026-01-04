#include <iostream>
#include "board.h"
#include "bitboard.h"
#include "moves.h"

int main() {
    Board b;
    moves::MoveList list;
    precompute_attack_tables();

    b.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR w KQkq - 0 4");
    b.print();

    return 0;
}