#ifndef BOARD_H
#define BOARD_H

#include <vector>

#include "bitboard.h"
#include "moves.h"
#include "types.h"
#include "zobrist.h"

struct StateInfo {
    U64 board_hash;
    U64 pawns_board_hash;
    int en_passant_square;
    PIECE_TYPE captured_piece;
    U8 possible_castling;
    U8 moves_without_capture;
};

enum CastlingMask : U8 {
    WHITE_OO0  = 0b0001, // White Queen Castle
    WHITE_OO = 0b0010, // White King Castle
    BLACK_OO0  = 0b0100, // Black Queen Castle
    BLACK_OO = 0b1000  // Black King Castle
};

class Board {
    // white -> first 6
    std::array<U64, 12> piece_bitboards = {};
    // information what piece is on which square
    PIECE_TYPE piece_board[64] = {};
    std::vector<StateInfo> history;
    U64 board_hash = 0ULL;
    U64 pawns_board_hash = 0ULL;

    // stored in 4 smallest bits
    // black king castle, queen castle, white king castle, queen castle,
    U8 possible_castling = 0b1111;

    U8 moves_without_capture = 0;
    uint halfmoves_number = 0;

    // Used to get n bb states from history
    std::vector<std::array<U64, 12>> bb_snapshots = {};
public:
    U64 occupied_bitboards[3] = {};
    SQUARE king_sq[2] = {};

    COLOR color_to_move = WHITE;
    int en_passant_square = NO_SQ;


    Board(){
        for (int i = 0; i < 64; ++i) piece_board[i] = NO_PIECE;
    }
    void print() const;

    // for tests and debugging
    bool operator==(const Board& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Board& board);

    template <bool UpdateHash = true>
    void add_piece(const COLOR color, const PIECE_TYPE piece_type, const SQUARE square) {
        set_bit(piece_bitboards[color * 6 + piece_type], square);
        set_bit(occupied_bitboards[color], square);
        set_bit(occupied_bitboards[BOTH], square);
        piece_board[square] = piece_type;

        if constexpr (UpdateHash) {
            board_hash ^= zobrist::piece_keys[square][zobrist::get_piece_idx(piece_type, color)];
            if (piece_type == PAWN) pawns_board_hash ^= zobrist::piece_keys[square][zobrist::get_piece_idx(PAWN, color)];
        }
    }
    template <bool UpdateHash = true>
    void remove_piece(const COLOR color, const PIECE_TYPE piece_type, const SQUARE square) {
        unset_bit(piece_bitboards[color * 6 + piece_type], square);
        unset_bit(occupied_bitboards[color], square);
        unset_bit(occupied_bitboards[BOTH], square);
        piece_board[square] = NO_PIECE;

        if constexpr (UpdateHash) {
            board_hash ^= zobrist::piece_keys[square][zobrist::get_piece_idx(piece_type, color)];
            if (piece_type == PAWN) pawns_board_hash ^= zobrist::piece_keys[square][zobrist::get_piece_idx(PAWN, color)];
        }
    }

    [[nodiscard]] U64 get_attacks_by_color(COLOR color) const;
    [[nodiscard]] bool is_square_attacked(SQUARE square, COLOR attacker) const;
    [[nodiscard]] bool is_in_check() const;

    // Returns a bitboard of all pieces of both colors attacking a square
    [[nodiscard]] U64 get_attackers_at_square(SQUARE square, U64 occ) const;
    // Return a bitboard of all sliding pieces of both colors attacking a square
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

    [[nodiscard]] bool is_repetition(int count=3) const;
    [[nodiscard]] bool is_fifty_moves() const {return moves_without_capture >= 100;}
    [[nodiscard]] U8 get_moves_without_capture() const {return moves_without_capture;}

    void reset_position();
    void clear_position();
    void load_fen_position(std::string fen);

    [[nodiscard]] U64 hash() const {return board_hash;}
    [[nodiscard]] U64 pawns_hash() const {return pawns_board_hash;}
    void generate_hash();
    void generate_pawns_hash();

    [[nodiscard]] COLOR get_color_at_sq(const SQUARE sq) const {
        if (get_bit(occupied_bitboards[BLACK], sq)) {
            return BLACK;
        }
        return WHITE;
    }

    [[nodiscard]] std::span<const std::array<U64, 12>> get_previous_bb(int ply = 1) const;

    [[nodiscard]] uint get_fullmove_number() const {return halfmoves_number * 2;}

    [[nodiscard]] U8 get_possible_castling() const {return possible_castling;}

    template <bool kingside>
    [[nodiscard]] bool has_castling_rights(const COLOR c) const {
        if constexpr (kingside) {
            if (c == WHITE) {
                return (possible_castling & WHITE_OO) != 0;
            }
            return (possible_castling & BLACK_OO) != 0;
        } else {
            if (c == WHITE) {
                return (possible_castling & WHITE_OO0) != 0;
            }
            return (possible_castling & BLACK_OO0) != 0;
        }
    }
};

#endif // BOARD_H