#ifndef CONFIG_H
#define CONFIG_H

namespace config {
    inline bool verbose = true;
    inline int transposition_table_size = 1024; // in MB
    constexpr int RFP_MARGIN_BASE = 120;
    constexpr int CHECK_TIME_AFTER_NODES = 2048;
    inline std::string author = "Tomasz Cach";
    inline std::string name = "Chess Engine";
}

#endif // CONFIG_H