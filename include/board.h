#ifndef BOARD_H
#define BOARD_H

#include <vector>

#include "bitboard.h"
#include "moves.h"
#include "transposition_table.h"
#include "types.h"

struct StateInfo {
    U64 board_hash;
    int en_passant_square;
    PIECE_TYPE captured_piece;
    U8 possible_castling;
    U8 moves_without_capture;
};

class Board {
    // white -> first 6
    U64 piece_bitboards[12] = {};
    // information what piece is on which square
    PIECE_TYPE piece_board[64] = {};
    std::vector<StateInfo> history;
    U64 board_hash = 0ULL;
public:
    U64 occupied_bitboards[3] = {};
    SQUARE king_sq[2] = {};

    COLOR color_to_move = WHITE;
    int en_passant_square = NO_SQ;
    // stored in 4 smallest bits
    // black king castle, queen castle, white king castle, queen castle,
    U8 possible_castling = 0b1111;
    U8 moves_without_capture = 0;


    Board(){
        for (int i = 0; i < 64; ++i) piece_board[i] = NO_PIECE;
        precompute_attack_tables();
        zobrist::init();
        tt::table.clear();
    }
    void print() const;

    // for tests and debugging
    bool operator==(const Board& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Board& board);

    void add_piece(COLOR color, PIECE_TYPE piece_type, SQUARE square);
    void remove_piece(COLOR color, PIECE_TYPE piece_type, SQUARE square);

    [[nodiscard]] U64 get_attacks_by_color(COLOR color) const;
    [[nodiscard]] bool is_square_attacked(SQUARE square, COLOR attacker) const;

    // Returns a bitboard of all pieces of both colors attacking a square
    [[nodiscard]] U64 get_attackers_at_square(SQUARE square, U64 occ) const;
    // Return a bitboard of all sliding pieces of both colors attakcing a square
    [[nodiscard]] U64 get_sliding_attackers(SQUARE square, U64 occ) const;

    [[nodiscard]] U64 get_piece_bitboard(const COLOR color, const PIECE_TYPE piece) const {
        return piece_bitboards[color * 6 + piece];
    }
    [[nodiscard]] const PIECE_TYPE* get_piece_board() const { return piece_board; }

    template<typename... Args>
    [[nodiscard]] U64 get_combined_bitboard(Args... indices) const{
        // Fold expression (C++17) - OR on all arguments
        return (piece_bitboards[indices] | ...);
    }

    void make_move(moves::Move move);
    void unmake_move(moves::Move move);
    void make_null_move();
    void unmake_null_move();

    [[nodiscard]] bool is_repetition() const;
    [[nodiscard]] int get_moves_without_capture() const;

    void reset_position();
    void clear_position();
    void load_fen_position(std::string fen);

    [[nodiscard]] U64 hash() const {return board_hash;}
    void generate_hash();

    [[nodiscard]] COLOR get_color_at_sq(const SQUARE sq) const {
        if (get_bit(occupied_bitboards[BLACK], sq)) {
            return BLACK;
        }
        return WHITE;
    }
};

#endif // BOARD_H