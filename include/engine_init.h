#ifndef CHESS_CORE_ENGINE_INIT_H
#define CHESS_CORE_ENGINE_INIT_H
#include "bitboard.h"
#include "zobrist.h"

namespace Engine {
    static bool is_initialized = false;

    inline void init() {
        if (is_initialized) return;

        precompute_attack_tables();
        zobrist::init();

        is_initialized = true;
    }
}

#endif // CHESS_CORE_ENGINE_INIT_H