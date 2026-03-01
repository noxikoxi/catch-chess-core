#include <random>
#include "zobrist.h"

namespace zobrist {
    U64 piece_keys[64][12];
    U64 color_key;
    U64 castle_keys[16];
    U64 en_passant_columns_keys[8];

    // Generate pseudo-random numbers for each key
    void init() {
        std::mt19937_64 gen(353123451248756);
        std::uniform_int_distribution<U64> dist(0, 0xFFFFFFFFFFFFFFFFULL);

        for (auto & piece_key : piece_keys) {
            for (unsigned long & pc : piece_key) {
                pc = dist(gen);
            }
        }
        color_key = dist(gen);
        for (unsigned long & castle_key : castle_keys) {
            castle_key = dist(gen);
        }
        for (unsigned long & en_passant_columns_key : en_passant_columns_keys) {
            en_passant_columns_key = dist(gen);
        }
    }
}