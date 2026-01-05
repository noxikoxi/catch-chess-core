#include "evaluation.h"
#include "bitboard.h"

// To inverse positions
constexpr int INVERSE_POS[64] = {
    56, 57, 58, 59, 60, 61, 62, 63,
    48, 49, 50, 51, 52, 53, 54, 55,
    40, 41, 42, 43, 44, 45, 46, 47,
    32, 33, 34, 35, 36, 37, 38, 39,
    24, 25, 26, 27, 28, 29, 30, 31,
    16, 17, 18, 19, 20, 21, 22, 23,
     8,  9, 10, 11, 12, 13, 14, 15,
     0,  1,  2,  3,  4,  5,  6,  7,
};

// PST (Piece-Square Tables)
// They are in a human-readable form: idx 0 = A8
constexpr int pawn_value_table_black[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
     5,  5, 10, 25, 25, 10,  5,  5,
     0,  0,  0, 20, 20,  0,  0,  0,
     5, -5,-10,  0,  0,-10, -5,  5,
     5, 10, 10,-20,-20, 10, 10,  5,
     0,  0,  0,  0,  0,  0,  0,  0,
};
constexpr int knight_value_table[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50,
};
constexpr int bishop_value_table[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20,
};
constexpr int rook_value_table[64] = {
    0,  0,  0,  0,  0,  0,  0,  0,
     5, 10, 10, 10, 10, 10, 10,  5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
     0,  0,  0,  5,  5,  0,  0,  0,
};
constexpr int queen_value_table[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
     -5,  0,  5,  5,  5,  5,  0, -5,
      0,  0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20,
};
constexpr int king_midgame_value_table[64] = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
     20, 20,  0,  0,  0,  0, 20, 20,
     20, 30, 10,  0,  0, 10, 30, 20
};
constexpr int king_endgame_value_table[64] = {
    -50,-40,-30,-20,-20,-30,-40,-50,
    -30,-20,-10,  0,  0,-10,-20,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-30,  0,  0,  0,  0,-30,-30,
    -50,-30,-30,-30,-30,-30,-30,-50
};

constexpr int knight_phase = 1;
constexpr int bishop_phase = 1;
constexpr int rook_phase = 2;
constexpr int queen_phase = 4;
constexpr int total_phase = 24;

int calculate_phase(const Board &b) {
    int phase = 0;
    phase += count_bits(b.get_piece_bitboard(WHITE, KNIGHT) | b.get_piece_bitboard(BLACK, KNIGHT)) * knight_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, BISHOP) | b.get_piece_bitboard(BLACK, BISHOP)) * bishop_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, ROOK)   | b.get_piece_bitboard(BLACK, ROOK))   * rook_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, QUEEN)  | b.get_piece_bitboard(BLACK, QUEEN))  * queen_phase;
    return phase;
}

template<PIECE_TYPE T, COLOR C>
int get_value_from_table(U64 bb) {
    int s = 0;
    while (bb) {
        auto sq = get_lsb_index(bb);
        if constexpr (C == WHITE) {
            sq = INVERSE_POS[sq];
        }
        if constexpr (T == PAWN) {
            s += pawn_value_table_black[sq];
        } else if constexpr (T == ROOK) {
            s += rook_value_table[sq];
        } else if constexpr (T == QUEEN) {
            s += queen_value_table[sq];
        } else if constexpr (T == BISHOP) {
            s += bishop_value_table[sq];
        } else if constexpr (T == KNIGHT) {
            s += knight_value_table[sq];
        }
        unset_lsb(bb);
    }
    return s;
}

int get_king_value(U64 bb, const COLOR c, const int phase) {
    int score = 0;
    while (bb) {
        int sq = get_lsb_index(bb);
        if (c == WHITE) sq = INVERSE_POS[sq];
        const int mg = king_midgame_value_table[sq];
        const int eg = king_endgame_value_table[sq];
        // Interpolation
        score += (mg * phase + eg * (total_phase - phase)) / total_phase;
        unset_lsb(bb);
    }
    return score;
}

int evaluate_board(const Board &b) {
    int white_score = 0;
    int black_score = 0;
    const int phase = calculate_phase(b);
    for (int type = PAWN; type <= QUEEN; ++type) {
        white_score += count_bits(b.get_piece_bitboard(WHITE, static_cast<PIECE_TYPE>(type))) * PIECE_VALUES[type];
        black_score += count_bits(b.get_piece_bitboard(BLACK, static_cast<PIECE_TYPE>(type))) * PIECE_VALUES[type];
    }
    // PST
    white_score += get_value_from_table<PAWN, WHITE>(b.get_piece_bitboard(WHITE, PAWN));
    white_score += get_value_from_table<KNIGHT, WHITE>(b.get_piece_bitboard(WHITE, KNIGHT));
    white_score += get_value_from_table<BISHOP, WHITE>(b.get_piece_bitboard(WHITE, BISHOP));
    white_score += get_value_from_table<ROOK, WHITE>(b.get_piece_bitboard(WHITE, ROOK));
    white_score += get_value_from_table<QUEEN, WHITE>(b.get_piece_bitboard(WHITE, QUEEN));

    black_score += get_value_from_table<PAWN, BLACK>(b.get_piece_bitboard(BLACK, PAWN));
    black_score += get_value_from_table<KNIGHT, BLACK>(b.get_piece_bitboard(BLACK, KNIGHT));
    black_score += get_value_from_table<BISHOP, BLACK>(b.get_piece_bitboard(BLACK, BISHOP));
    black_score += get_value_from_table<ROOK, BLACK>(b.get_piece_bitboard(BLACK, ROOK));
    black_score += get_value_from_table<QUEEN, BLACK>(b.get_piece_bitboard(BLACK, QUEEN));

    white_score += get_king_value(b.get_piece_bitboard(WHITE, KING), WHITE, phase);
    black_score += get_king_value(b.get_piece_bitboard(BLACK, KING), BLACK, phase);

    const int score = white_score - black_score;
    // Negamax variant: * -1 for black
    return (b.color_to_move == WHITE) ? score : -score;
}
