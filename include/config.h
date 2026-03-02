#ifndef CONFIG_H
#define CONFIG_H

#include <string>

namespace config {
    inline bool verbose = true;

    // Common
    constexpr size_t MAX_LEGAL_MOVES = 256;

    // MINIMAX
    inline unsigned int transposition_table_size = 1024; // in MB
    constexpr unsigned int PAWN_HASH_TABLE_SIZE = 32768; // 2^15
    constexpr int RFP_MARGIN_BASE = 120;
    constexpr int CHECK_TIME_AFTER_NODES = 2048;

    // MCTS
    constexpr int BATCH_SIZE = 16; // Sweet spot, faster than 32

    constexpr std::string author = "Tomasz Cach";
    inline std::string name = "Chess Engine v1.0";
}

#endif // CONFIG_H