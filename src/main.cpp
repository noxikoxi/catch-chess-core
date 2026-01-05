#include <iostream>
#include <ostream>

#include "board.h"
#include "moves.h"
#include "search.h"

int main() {
    Board b;

    b.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR b KQkq - 0 1");
    find_best_move(b, 10, 2000);
    b.print();

    return 0;
}
