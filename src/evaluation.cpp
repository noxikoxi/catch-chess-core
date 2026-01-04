#include "evaluation.h"
#include "bitboard.h"

constexpr int PIECE_VALUES[6] = {1, 3, 3, 5, 9, 0};

int evaluate_board(const Board &b) {
    int white_material = 0;
    int black_material = 0;
    for (int type = PAWN; type <= QUEEN; ++type) {
        white_material += count_bits(b.get_piece_bitboard(WHITE, static_cast<PIECE_TYPE>(type))) * PIECE_VALUES[type];
        black_material += count_bits(b.get_piece_bitboard(BLACK, static_cast<PIECE_TYPE>(type))) * PIECE_VALUES[type];
    }
    const int score = white_material - black_material;
    // Negamax variant: * -1 for black
    return (b.color_to_move == WHITE) ? score : -score;
}
