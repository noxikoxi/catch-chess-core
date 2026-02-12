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

// [piece_type][mobility_range][phase: 0-MG, 1-EG]
// mobility range: 0, 1, 2, 4, 8, 12
constexpr int mobility_points[4][6][2] = {
    { // 1: KNIGHT
            {-20, -30}, {-10, -15}, {0, 0}, {10, 10}, {15, 15}, {20, 20}
    },
    { // 2: BISHOP
            {-20, -30}, {-10, -15}, {0, 0}, {15, 15}, {30, 35}, {45, 50}
    },
    { // 3: ROOK
            {-15, -25}, {-5, -15}, {0, 0}, {15, 20}, {35, 50}, {55, 80}
    },
    { // 4: QUEEN
            {-10, -20}, {-5, -10}, {0, 0}, {10, 15}, {25, 45}, {45, 90}
    },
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

int get_mobility_index(const int count) {
    if (count <= 2) return count; // 0, 1, 2
    if (count <= 4) return 3;    // 3-4
    if (count <= 8) return 4;    // 5-8
    return 5;                    // 9+
}

template<PIECE_TYPE T>
void add_mobility_score(const Board &b, const U64 mobility_area, const COLOR c, int& mg, int& eg) {
    const U64 occupancy = b.occupied_bitboards[BOTH];
    U64 pieces = b.get_piece_bitboard(c, T);
    while (pieces) {
        const auto sq = static_cast<SQUARE>(get_lsb_index(pieces));

        U64 attacks = 0;
        if constexpr (T == KNIGHT)      attacks = knight_attacks[sq];
        else if constexpr (T == BISHOP) attacks = get_bishop_attacks(sq, occupancy);
        else if constexpr (T == ROOK)   attacks = get_rook_attacks(sq, occupancy);
        else if constexpr (T == QUEEN)  attacks = get_queen_attacks(sq, occupancy);

        // Free spaces that piece can move to
        const auto move_count = count_bits(attacks & mobility_area);
        const auto moves_idx = get_mobility_index(move_count);

        mg += mobility_points[T-1][moves_idx][0]; // Middle game points
        eg += mobility_points[T-1][moves_idx][1]; // End game points

        unset_lsb(pieces);
    }
}

int get_all_mobility(const Board& b, const int phase, const COLOR c) {
    const auto enemy_color = static_cast<COLOR>(c ^ 1);
    const U64 mobility_area = ~(b.occupied_bitboards[c] | get_pawn_attacks(b.get_piece_bitboard(enemy_color, PAWN), enemy_color));
    int mg = 0;
    int eg = 0;

    add_mobility_score<KNIGHT>(b, mobility_area, c, mg, eg);
    add_mobility_score<BISHOP>(b, mobility_area, c, mg, eg);
    add_mobility_score<ROOK>(b, mobility_area, c, mg, eg);
    add_mobility_score<QUEEN>(b, mobility_area, c, mg, eg);

    return (mg * phase + eg * (total_phase - phase)) / total_phase;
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

    // MOBILITY
    white_score += get_all_mobility(b, phase, WHITE);
    black_score += get_all_mobility(b, phase, BLACK);

    const int score = white_score - black_score;
    // Negamax variant: * -1 for black
    return (b.color_to_move == WHITE) ? score : -score;
}

// --- Functions For SEE ---

inline int get_piece_value(const PIECE_TYPE piece) {
    if (piece == KING) return 10000;
    return PIECE_VALUES[piece];
}

// attackers - squares from which pieces are attacking
U64 get_least_valuable_attacker(const U64 attackers, const COLOR color, const Board& b, PIECE_TYPE& found_type) {
    for (int piece = PAWN; piece <= KING; ++piece) {
        const auto pt = static_cast<PIECE_TYPE>(piece);
        if ( const U64 subset = attackers & b.get_piece_bitboard(color, pt) ) {
            found_type = pt;
            return subset & -subset; // Single bit
        }
    }
    return 0; // No attackers found
}

int see(const Board &b, const moves::Move m) {
    const auto from = moves::get_from(m);
    const auto to = moves::get_to(m);

    const auto piece_board= b.get_piece_board();
    const PIECE_TYPE captured = piece_board[to];
    PIECE_TYPE attacker = piece_board[from];

    auto occ = b.occupied_bitboards[BOTH];
    auto attackers = b.get_attackers_at_square(to, occ);

    U64 from_bb = 1ULL << from;
    const U64 sliding_pieces = b.get_combined_bitboard(BISHOP, ROOK, QUEEN, BISHOP+6, ROOK+6, QUEEN+6);

    // Gain array to store potential score at each step
    int gain[32], d = 0;
    gain[0] = get_piece_value(captured);

    // Simulate trades
    do {
        d++;
        gain[d] = get_piece_value(attacker) - gain[d - 1];

        // Return if failed trade
        if (std::max(-gain[d-1], gain[d]) < 0) break;

        // Update bitboards
        attackers ^= from_bb;
        occ ^= from_bb;

        // Update new attacks (x-ray attacks)
        if (from_bb & sliding_pieces) {
            attackers |= b.get_sliding_attackers(to, occ);
        }

        attackers &= occ;

        from_bb = get_least_valuable_attacker(attackers, static_cast<COLOR>((b.color_to_move + d) % 2), b, attacker);
    }while (from_bb);

    // Backtrack gains
    while (--d > 0) {
        gain[d-1] = -std::max(-gain[d-1], gain[d]);
    }
    return gain[0];
}
