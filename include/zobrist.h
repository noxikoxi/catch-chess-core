#ifndef CHESSENGINE_ZOBRIST_H
#define CHESSENGINE_ZOBRIST_H

#include "types.h"

namespace zobrist {
    extern U64 piece_keys[64][12];
    extern U64 color_key;
    extern U64 castle_keys[16];
    extern U64 en_passant_columns_keys[8]; // for each square

    void init();
    inline int get_piece_idx(const PIECE_TYPE piece, const COLOR color) {
        return static_cast<int>(piece) + (color == BLACK ? 6 : 0);
    }
}


#endif //CHESSENGINE_ZOBRIST_H