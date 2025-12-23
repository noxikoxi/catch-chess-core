#include <iostream>
#include "board.h"
#include "bitboard.h"
#include "moves.h"

int main() {
    Board b;
    moves::MoveList list;
    precompute_attack_tables();

    b.add_piece(WHITE, KNIGHT, E4);
    b.add_piece(WHITE, PAWN, F6);
    b.add_piece(WHITE, KING, E1);
    b.add_piece(WHITE, ROOK, H1);
    b.add_piece(WHITE, QUEEN, H8);
    b.add_piece(WHITE, PAWN, A7);

    b.add_piece(BLACK, QUEEN, D6);
    b.add_piece(BLACK, PAWN, B8);
    b.add_piece(BLACK, PAWN, H4);
    b.add_piece(BLACK, PAWN, E8);
    b.add_piece(BLACK, KNIGHT, F1);
    b.add_piece(BLACK, ROOK, F2);
    b.print();

    moves::generate_moves(b, list);

    return 0;
}