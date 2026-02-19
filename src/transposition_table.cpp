#include <random>
#include "transposition_table.h"

#include "config.h"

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

namespace tt {
    TranspositionTable table(config::transposition_table_size);
}

TranspositionTable::TranspositionTable(const size_t mb_size) {
    size = (mb_size * 1024 * 1024) / sizeof(TTEntry);
    table = new TTEntry[size];
}

TranspositionTable::~TranspositionTable() {
    delete[] table;
}

void TranspositionTable::clear() const {
    for (size_t i = 0; i < size; i++) table[i] = TTEntry{0, 0, 0, 0, HashFlag::EXACT, 0};
}

void TranspositionTable::store(const U64 key, const int depth, const int score, const HashFlag flag, const moves::Move best_move, const uint8_t age) const {
    TTEntry& entry = table[key % size];

    if (entry.key == 0 || entry.age != age || depth >= entry.depth) {
        entry.key = key;
        entry.score = static_cast<int16_t>(score);
        entry.depth = static_cast<uint16_t>(depth);
        entry.age = age;
        entry.flag = flag;
        entry.best_move = best_move;
    }
}

void TranspositionTable::resize(const size_t mb_size) {
    delete[] table;
    size = (mb_size * 1024 * 1024) / sizeof(TTEntry);
    table = new TTEntry[size];
    clear();
}

TTEntry* TranspositionTable::get(const U64 key) const {
    TTEntry& entry = table[key % size];
    if (entry.key == key) return &entry;
    return nullptr;
}
