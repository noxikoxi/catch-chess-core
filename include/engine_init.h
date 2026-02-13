#ifndef CHESSENGINE_ENGINE_INIT_H
#define CHESSENGINE_ENGINE_INIT_H
#include "bitboard.h"
#include "evaluation.h"
#include "transposition_table.h"

namespace Engine {
    static bool is_initialized = false;

    inline void init() {
        if (is_initialized) return;

        precompute_attack_tables();
        precompute_evaluation_masks();
        zobrist::init();

        is_initialized = true;
    }
}

#endif //CHESSENGINE_ENGINE_INIT_H