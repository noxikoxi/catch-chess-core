#include <moves.h>
#include <utils.h>

namespace moves {
    inline Move moveList[256];
    inline int moveCount = 0;



    void generate_moves(const Board& board, MoveList& list) {
        moveCount = 0;
        COLOR player = board.color_to_move;

        // generate_pawn_moves(board, list);
        // generate_knight_moves(board, list);
        // generate_sliders_moves(board, list);
        // generate_king_moves(board, list);
    }

    std::string to_string(const Move move) {
        if (move == 0) return "0000";
        std::string str;
        const auto from = get_from(move);
        const auto to = get_to(move);

        str += static_cast<char>('a' + (from % 8));
        str += static_cast<char>('1' + (from / 8));
        str += static_cast<char>('a' + (to % 8));
        str += static_cast<char>('1' + (to / 8));

        switch (get_flag(move)) {
            case PROMOTION_KNIGHT:
            case PC_KNIGHT:
                str += "n";
                break;
            case PROMOTION_BISHOP:
            case PC_BISHOP:
                str += "b";
                break;
            case PROMOTION_ROOK:
            case PC_ROOK:
                str += "r";
                break;
            case PROMOTION_QUEEN:
            case PC_QUEEN:
                str += "q";
                break;
            default:
                break;
        }

        return str;
    }
}