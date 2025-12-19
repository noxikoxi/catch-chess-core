#ifndef MOVES_H
#define MOVES_H

#include <types.h>
#include <string>
#include <board.h>

namespace moves {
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
        DOUBLE_PUSH,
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
        Move moves[256]; // 256 * 2B = 512B, aligned by 64 for CPU
        int moveCount = 0;

        void add(const Move m) { moves[moveCount++] = m; }
        Move* begin() { return moves; }
        Move* end() { return moves + moveCount; }
        int size() const { return moveCount; }
    };

    inline Move create_move(const int from, const int to, const MoveFlag flag) {
        return (from & 0x3F) | ((to & 0x3F) << 6) | (flag << 12);
    }

    inline int get_from(const Move move) { return move & 0x3F;}
    inline int get_to(const Move move) { return (move >> 6) & 0x3F;}
    inline MoveFlag get_flag(const Move move) { return static_cast<MoveFlag>(move >> 12);}

    void generate_moves(const Board& board);

    std::string to_string(Move move);
}

#endif // MOVES_H