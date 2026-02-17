#ifndef CONFIG_H
#define CONFIG_H

#include <string>

namespace config {
    inline bool verbose = true;
    constexpr int transposition_table_size = 1024; // in MB
    constexpr unsigned int PAWN_HASH_TABLE_SIZE = 32768; // 2^15
    constexpr int RFP_MARGIN_BASE = 120;
    constexpr int CHECK_TIME_AFTER_NODES = 2048;
    constexpr std::string author = "Tomasz Cach";
    constexpr std::string name = "Chess Engine";
}

#endif // CONFIG_H