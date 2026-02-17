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

// Single Pawn Masks
constexpr U64 pawn_neighboring_cols[8] = {
    COLS_MASKS[1],
    COLS_MASKS[0] | COLS_MASKS[2],
    COLS_MASKS[1] | COLS_MASKS[3],
    COLS_MASKS[2] | COLS_MASKS[4],
    COLS_MASKS[3] | COLS_MASKS[4],
    COLS_MASKS[4] | COLS_MASKS[5],
    COLS_MASKS[5] | COLS_MASKS[6],
    COLS_MASKS[6]
};

// values for passed pawns per row (0-7)
constexpr int passed_pawn_bonus[2][8] = {
    {0, 0, 10, 20, 40, 60, 100, 0}, // MG
    {0, 0, 15, 30, 60, 160, 260, 0} // EG
};

constexpr int chain_bonus[2][8] = {
    {0, 3, 6, 9, 12, 15, 18, 0}, // MG
    {0, 5, 10, 12, 15, 20, 25, 0} // EG
};

constexpr int shield_penalty[3] = { 0, 10, 30 };
constexpr int storm_penalty[8] = { 0, 50, 30, 15, 5, 0, 0, 0 };

// Tables with wighted attack points for king safety
constexpr int attack_weight[6] = {
    0,      // NO_PIECE
    0,      // PAWN
    2,      // KNIGHT
    2,      // BISHOP
    3,      // ROOK
    5       // QUEEN
};

// Table to get score from cummulative attack points on king
static const int safety_table[100] = {
    0,  0,   1,   2,   3,   5,   7,   9,  12,  15,
  18,  22,  26,  30,  35,  39,  44,  50,  56,  62,
  68,  75,  82,  85,  89,  97, 105, 113, 122, 131,
 140, 150, 169, 180, 191, 202, 213, 225, 237, 248,
 260, 272, 283, 295, 307, 319, 330, 342, 354, 366,
 377, 389, 401, 412, 424, 436, 448, 459, 471, 483,
 494, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500
};

// [piece_type][mobility_range][phase: 0-MG, 1-EG]
// mobility range: 0, 1, 2, 4, 8, 12
constexpr int mobility_points[4][6][2] = {
    { // 1: KNIGHT
            {-10, -20}, {-10, -15}, {0, 0}, {10, 10}, {15, 15}, {20, 20}
    },
    { // 2: BISHOP
            {-10, -20}, {-10, -15}, {0, 0}, {15, 15}, {24, 28}, {28, 35}
    },
    { // 3: ROOK
            {-10, -20}, {-5, -15}, {0, 0}, {15, 20}, {28, 42}, {35, 60}
    },
    { // 4: QUEEN
            {-5, -15}, {-5, -10}, {0, 0}, {10, 15}, {20, 35}, {40, 60}
    },
};

alignas(64) U64 passed_pawn_cols_masks[2][64] = {};
constexpr unsigned int PHT_MASK = config::PAWN_HASH_TABLE_SIZE - 1;

void precompute_evaluation_masks() {
    // passed_pawn_cols_masks
    for (int sq = 0; sq < 64; ++sq) {
        const int row = sq / 8;
        const int col = sq % 8;
        const U64 adjacent_files = COLS_MASKS[col] | pawn_neighboring_cols[col];

        // WHITE
        U64 white_rows_ahead = 0;
        for (int next_row = row + 1; next_row < 8; ++next_row) {
            white_rows_ahead |= ROWS_MASKS[next_row];
        }
        passed_pawn_cols_masks[WHITE][sq] = adjacent_files & white_rows_ahead;

        // BLACK
        U64 black_rows_ahead = 0;
        for (int next_row = row - 1; next_row >= 0; --next_row) {
            black_rows_ahead |= ROWS_MASKS[next_row];
        }
        passed_pawn_cols_masks[BLACK][sq] = adjacent_files & black_rows_ahead;
    }
}

constexpr int knight_phase = 1;
constexpr int bishop_phase = 1;
constexpr int rook_phase = 2;
constexpr int queen_phase = 4;
constexpr int total_phase = 24;

inline int calculate_phase(const Board &b) {
    int phase = 0;
    phase += count_bits(b.get_piece_bitboard(WHITE, KNIGHT) | b.get_piece_bitboard(BLACK, KNIGHT)) * knight_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, BISHOP) | b.get_piece_bitboard(BLACK, BISHOP)) * bishop_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, ROOK)   | b.get_piece_bitboard(BLACK, ROOK))   * rook_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, QUEEN)  | b.get_piece_bitboard(BLACK, QUEEN))  * queen_phase;
    return phase;
}

inline int get_phase_score(const int mg_score, const int eg_score, const int phase) {
    return (mg_score * phase + eg_score * (total_phase - phase)) / total_phase;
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

template<COLOR C>
void add_king_value(U64 bb, int &mg, int &eg) {
    while (bb) {
        int sq = get_lsb_index(bb);
        if constexpr (C == WHITE) {
            sq = INVERSE_POS[sq];
            mg += king_midgame_value_table[sq];
            eg += king_endgame_value_table[sq];
        }else {
            mg -= king_midgame_value_table[sq];
            eg -= king_endgame_value_table[sq];
        }
        unset_lsb(bb);
    }
}

int get_mobility_index(const int count) {
    if (count <= 2) return count; // 0, 1, 2
    if (count <= 4) return 3;    // 3-4
    if (count <= 8) return 4;    // 5-8
    return 5;                    // 9+
}

template<PIECE_TYPE T, COLOR C>
void add_mobility_score(const Board &b, const U64 mobility_area, int& mg, int& eg) {
    const U64 occupancy = b.occupied_bitboards[BOTH];
    U64 pieces = b.get_piece_bitboard(C, T);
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

        if constexpr (C == WHITE) {
            mg += mobility_points[T-1][moves_idx][0]; // Middle game points
            eg += mobility_points[T-1][moves_idx][1]; // End game points
        }else {
            mg -= mobility_points[T-1][moves_idx][0]; // Middle game points
            eg -= mobility_points[T-1][moves_idx][1]; // End game points
        }

        unset_lsb(pieces);
    }
}

template<COLOR C>
void add_all_mobility(const Board& b, int &mg, int &eg) {
    const auto enemy_color = static_cast<COLOR>(C ^ 1);
    const U64 mobility_area = ~(b.occupied_bitboards[C] | get_pawn_attacks(b.get_piece_bitboard(enemy_color, PAWN), enemy_color));

    add_mobility_score<KNIGHT, C>(b, mobility_area, mg, eg);
    add_mobility_score<BISHOP, C>(b, mobility_area, mg, eg);
    add_mobility_score<ROOK, C>(b, mobility_area, mg, eg);
    add_mobility_score<QUEEN, C>(b, mobility_area, mg, eg);
}

// Relative row for a pawn (how close one is to promotion)
inline int get_relative_row(const int square, const COLOR c) {
    const int row = square / 8;
    return (c == WHITE) ? row : 7 - row;
}

// This function converts 64 bits pawns bitboard to 8bit (only columns with pawns)
inline uint8_t get_cols_mask(U64 pawns) {
    pawns |= pawns >> 8;
    pawns |= pawns >> 16;
    pawns |= pawns >> 32;
    return static_cast<uint8_t>(pawns); // Only last 8 bits
}

// Passed pawn (no opponents in front on the same and adjacent cols)
template <COLOR C>
U64 get_passed_pawns_mask(const Board& b, U64 my_pawns) {
    const U64 enemy_pawns = b.get_piece_bitboard(static_cast<COLOR>(C ^ 1), PAWN);
    U64 passed = 0;

    while (my_pawns) {
        const int sq = get_lsb_index(my_pawns);
        if (!(enemy_pawns & passed_pawn_cols_masks[C][sq])) {
            passed |= (1ULL << sq);
        }
        unset_lsb(my_pawns);
    }
    return passed;
}

template <COLOR C>
ScorePair evaluate_pawns(const Board& b) {
    const U64 pawns = b.get_piece_bitboard(C, PAWN);
    int mg = 0, eg = 0;
    if (!pawns) return {0 ,0};

    //  Duo (Phalanx) - Two pawns in the same row
    const U64 duo_mask = ((pawns << 1) & ~COLS_MASKS[0]) |
                         ((pawns >> 1) & ~COLS_MASKS[7]);
    const U64 duo_pawns = pawns & duo_mask;

    // Pawn Chain (Defended) - Protected pawns
    // Check which squares are attacked by our pawns
    // and see if any of our other pawns stand there.
    U64 chain_pawns = 0;
    if constexpr (C == WHITE) {
        chain_pawns = pawns & (((pawns << 7) & ~COLS_MASKS[7]) | ((pawns << 9) & ~COLS_MASKS[0]));
    } else {
        chain_pawns = pawns & (((pawns >> 7) & ~COLS_MASKS[0]) | ((pawns >> 9) & ~COLS_MASKS[7]));
    }

    // Passed Pawns
    const U64 passed_pawns = get_passed_pawns_mask<C>(b, pawns);

    // Duo Passed Pawns
    const U64 duo_passed = passed_pawns & duo_pawns;

    // Single Passed Pawn
    const U64 single_passed = passed_pawns ^ duo_passed;

    // --- Calculate Score  ---

    // Score Chain
    U64 temp = chain_pawns;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);
        mg += chain_bonus[0][row];
        eg += chain_bonus[1][row];
        unset_lsb(temp);
    }

    // Score Single Passed
    temp = single_passed;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);
        mg += passed_pawn_bonus[0][row];
        eg += passed_pawn_bonus[1][row];
        unset_lsb(temp);
    }

    // Score Duo
    temp = duo_pawns;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);

        // Duo is strong in MG for center control
        mg += 3 + row;
        eg += 2 + row;
        unset_lsb(temp);
    }

    // Score Duo Passed
    temp = duo_passed;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);
        mg += passed_pawn_bonus[0][row] + 15;
        eg += passed_pawn_bonus[1][row] + 25;
        unset_lsb(temp);
    }

    const auto pawns_cols = get_cols_mask(pawns);
    const int total_pawn_count = count_bits(pawns);
    const int cols_with_pawns_count = count_bits(pawns_cols);

    // Doubled
    if (const int doubled_count = total_pawn_count - cols_with_pawns_count; doubled_count > 0) {
        mg -= doubled_count * 10;
        eg -= doubled_count * 15;
    }

    // Pawn Islands
    const uint8_t islands_mask = pawns_cols & ~(pawns_cols << 1);
    if (const int n_islands = count_bits(islands_mask); n_islands > 1) {
        mg += (n_islands - 1) * -6;
        eg += (n_islands - 1) * -10;
    }

    // Isolated Pawns
    const uint8_t left_neighbors = pawns_cols << 1;
    const uint8_t right_neighbors = pawns_cols >> 1;
    uint8_t isolated_cols = pawns_cols & ~(left_neighbors | right_neighbors);

    while (isolated_cols) {
        const int col = get_lsb_index(isolated_cols);
        const int count_in_col = count_bits(pawns & COLS_MASKS[col]);

        mg -= count_in_col * 8;
        eg -= count_in_col * 12;

        isolated_cols &= (isolated_cols - 1);
    }

    return {mg, eg};
}

ScorePair get_pawn_score(const Board& b) {
    const U64 key = b.pawns_hash();
    const auto idx = key & PHT_MASK;

    if (pawn_hash_table[idx].key == key) {
        // Return from cache
        return {pawn_hash_table[idx].mg_score, pawn_hash_table[idx].eg_score};
    }

    // Not in cache, need calculations
    const ScorePair white = evaluate_pawns<WHITE>(b);
    const ScorePair black = evaluate_pawns<BLACK>(b);

    const int total_mg = white.mg - black.mg;
    const int total_eg = white.eg - black.eg;

    // Store in memory
    pawn_hash_table[idx].key = key;
    pawn_hash_table[idx].mg_score = total_mg;
    pawn_hash_table[idx].eg_score = total_eg;

    return {total_mg, total_eg};
}

// -- KING SAFETY ---

template <COLOR C>
int evaluate_pawn_pos_penalty(const int king_row, const int king_col, const int king_sq, const U64 my_pawns, const U64 enemy_pawns) {
    // After castling king should have pawns in front
    int penalty = 0;
    const U64 storm_zone = passed_pawn_cols_masks[C][king_sq];
    int no_shield_pawns_count = (king_col == 0 || king_col == 7) ? 2 : 3;

    // Rows in front of the King (distance from king in rows)
    const int r1 = (C == WHITE) ? king_row + 1 : king_row - 1;
    const int r2 = (C == WHITE) ? king_row + 2 : king_row - 2;

    if (r1 < 0 || r1 > 7) return 0;

    // Check Shield
    if (const auto p_bb_1 = my_pawns & storm_zone & ROWS_MASKS[r1]; p_bb_1) {
        const auto pawns_count = count_bits(p_bb_1);
        no_shield_pawns_count -= pawns_count;
    }
    if (const auto p_bb_2 = my_pawns & storm_zone & ROWS_MASKS[r2]; p_bb_2) {
        const auto pawns_count = count_bits(p_bb_2);
        no_shield_pawns_count -= pawns_count;
        penalty += pawns_count * shield_penalty[1];
    }

    penalty += no_shield_pawns_count * shield_penalty[2];

    // Check Pawn Storm
    U64 stormers = enemy_pawns & storm_zone;

    while (stormers) {
        const int sq = get_lsb_index(stormers);
        const int row = sq / 8;
        penalty += storm_penalty[std::abs(row - king_row)];
        unset_lsb(stormers);
    }

    return penalty;
}

template <COLOR C>
int evaluate_king_safety(const Board& b) {
    int score = 0;
    const int king_sq = b.king_sq[C];
    const int king_col = king_sq % 8;
    const int king_row = king_sq / 8;

    const auto pawns = b.get_piece_bitboard(C, PAWN);
    const auto enemy_pawns = b.get_piece_bitboard(static_cast<COLOR>(C^1), PAWN);

    // Pawn Shield & Pawn Storm
    // King's Side & Queen's Side
    if (king_col <= 2 || king_col >= 5) {
        score -= evaluate_pawn_pos_penalty<C>(king_row, king_col, king_sq, pawns, enemy_pawns);
    }else {
        // King in center
        // Penalty for no castling
        score -= 50;
    }

    // Attacker Count
    const auto enemy = static_cast<COLOR>(C ^ 1);
    const U64 king_zone = king_attacks[king_sq];
    const U64 occupancy = b.occupied_bitboards[BOTH];

    int attack_units = 0;
    int attackers_count = 0;

    // Need to consider attacks from every opponent's piece

    // KNIGHTS
    U64 knights = b.get_piece_bitboard(enemy, KNIGHT);
    while (knights) {
        if (const int sq = get_lsb_index(knights); knight_attacks[sq] & king_zone) {
            attack_units += attack_weight[KNIGHT];
            attackers_count++;
        }
        unset_lsb(knights);
    }

    // BISHOPS
    U64 bishops = b.get_piece_bitboard(enemy, BISHOP);
    while (bishops) {
        if (const int sq = get_lsb_index(bishops); get_bishop_attacks(sq, occupancy) & king_zone) {
            attack_units += attack_weight[BISHOP];
            attackers_count++;
        }
        unset_lsb(bishops);
    }

    // ROOKS
    U64 rooks = b.get_piece_bitboard(enemy, ROOK);
    while (rooks) {
        if (const int sq = get_lsb_index(rooks); get_rook_attacks(sq, occupancy) & king_zone) {
            attack_units += attack_weight[ROOK];
            attackers_count++;
        }
        unset_lsb(rooks);
    }

    // QUEENS
    U64 queens = b.get_piece_bitboard(enemy, QUEEN);
    while (queens) {
        if (const int sq = get_lsb_index(queens); get_queen_attacks(sq, occupancy) & king_zone) {
            attack_units += attack_weight[QUEEN];
            attackers_count++;
        }
        unset_lsb(queens);
    }

    // Only one attacker is not important
    if (attackers_count > 1) {
        // Table index safety
        if (attack_units > 99) attack_units = 99;
        score -= safety_table[attack_units];
    }

    return score;
}

int evaluate_board(const Board &b) {
    int total_score = 0;
    int mg=0, eg=0;
    const int phase = calculate_phase(b);
    for (int type = PAWN; type <= QUEEN; ++type) {
        total_score += count_bits(b.get_piece_bitboard(WHITE, static_cast<PIECE_TYPE>(type))) * PIECE_VALUES[type];
        total_score -= count_bits(b.get_piece_bitboard(BLACK, static_cast<PIECE_TYPE>(type))) * PIECE_VALUES[type];
    }
    // PST
    total_score += get_value_from_table<PAWN, WHITE>(b.get_piece_bitboard(WHITE, PAWN));
    total_score += get_value_from_table<KNIGHT, WHITE>(b.get_piece_bitboard(WHITE, KNIGHT));
    total_score += get_value_from_table<BISHOP, WHITE>(b.get_piece_bitboard(WHITE, BISHOP));
    total_score += get_value_from_table<ROOK, WHITE>(b.get_piece_bitboard(WHITE, ROOK));
    total_score += get_value_from_table<QUEEN, WHITE>(b.get_piece_bitboard(WHITE, QUEEN));

    total_score -= get_value_from_table<PAWN, BLACK>(b.get_piece_bitboard(BLACK, PAWN));
    total_score -= get_value_from_table<KNIGHT, BLACK>(b.get_piece_bitboard(BLACK, KNIGHT));
    total_score -= get_value_from_table<BISHOP, BLACK>(b.get_piece_bitboard(BLACK, BISHOP));
    total_score -= get_value_from_table<ROOK, BLACK>(b.get_piece_bitboard(BLACK, ROOK));
    total_score -= get_value_from_table<QUEEN, BLACK>(b.get_piece_bitboard(BLACK, QUEEN));

    add_king_value<WHITE>(b.get_piece_bitboard(WHITE, KING), mg, eg);
    add_king_value<BLACK>(b.get_piece_bitboard(BLACK, KING), mg, eg);

    // MOBILITY
    add_all_mobility<WHITE>(b, mg, eg);
    add_all_mobility<BLACK>(b, mg, eg);

    // PAWNS and PAWNS STRUCTURE
    const ScorePair pawn_score = get_pawn_score(b);
    mg += pawn_score.mg;
    eg += pawn_score.eg;

    // King Safety (should not be calculated in late game)
    if (phase >= 4) {
        mg +=  evaluate_king_safety<WHITE>(b);
        mg -=  evaluate_king_safety<BLACK>(b);
    }
    // Negamax variant: * -1 for black
    total_score += get_phase_score(mg, eg, phase);
    return (b.color_to_move == WHITE) ? total_score : -total_score;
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
