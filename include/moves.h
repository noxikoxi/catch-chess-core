#ifndef CHESS_CORE_MOVES_H
#define CHESS_CORE_MOVES_H

#include <string>
#include "types.h"

class Board;

namespace moves {
    constexpr size_t MAX_LEGAL_MOVES = 256;
    using Move = uint16_t;
    /*
        16 bits structure:
        0-5:    Square from (0-63)
        6-11:   Square to   (0-63)
        12-15:  Flags
    */

    // 4 bits (0-13)
    enum MoveFlag : Move {
        QUIET,
        CAPTURE,
        KING_CASTLE,
        QUEEN_CASTLE,
        EN_PASSANT,
        PROMOTION_KNIGHT,
        PROMOTION_BISHOP,
        PROMOTION_ROOK,
        PROMOTION_QUEEN,
        PC_KNIGHT, // Promotion + Capture
        PC_BISHOP,
        PC_ROOK,
        PC_QUEEN,
    };

    struct MoveList {
        alignas(64) Move moves[MAX_LEGAL_MOVES] = {};
        int moves_count = 0;

        void add(const Move m) { moves[moves_count++] = m; }
        [[nodiscard]] const Move* begin() const { return moves; }
        [[nodiscard]] const Move* end() const { return moves + moves_count; }
        [[nodiscard]] int size() const { return moves_count; }
        void print() const;
    };

    inline Move create_move(const int from, const int to, const MoveFlag flag) {
        return (from & 0x3F) | ((to & 0x3F) << 6) | (flag << 12);
    }
    Move parse_string_to_move(Board &b, const std::string& move_str);


    inline SQUARE get_from(const Move move) { return static_cast<SQUARE>(move & 0x3F);}
    inline SQUARE get_to(const Move move) { return static_cast<SQUARE>((move >> 6) & 0x3F);}
    inline MoveFlag get_flag(const Move move) { return static_cast<MoveFlag>(move >> 12);}
    inline PIECE_TYPE get_promoted_piece(const int flag) {
        if (flag >= PROMOTION_KNIGHT && flag <= PC_QUEEN) {
            static constexpr PIECE_TYPE promo_map[] = { KNIGHT, BISHOP, ROOK, QUEEN };
            return promo_map[(flag - PROMOTION_KNIGHT) % 4];
        }
        return NO_PIECE;
    }

    Move mirror_move(Move move);

    // Generates pseudo-legal moves (king may be attacked after those moves)
    void generate_moves(const Board& board, MoveList& list);
    void generate_moves_qsearch(const Board& board, MoveList& list);
    // qsearch = true: only captures, enpassant and promotions
    void generate_legal_moves(Board& board, MoveList& list, bool qsearch = false);

    std::string to_string(Move move, bool uci=false);
}

#endif // CHESS_CORE_MOVES_H