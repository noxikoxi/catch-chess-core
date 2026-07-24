#ifndef CHESS_CORE_BENCH_H
#define CHESS_CORE_BENCH_H
#include <string>
#include <vector>
#include "uci.h"
#include "types.h"

namespace benchmark {
    const std::vector<std::pair<std::string, std::string>> BENCH_POSITIONS = {
        {"Startpos", "startpos"},
        {"Kiwiete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -"},
        {"Middlegame", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"},
        {"Endgame", "8/2p1p3/P2p4/KP5r/1R3p1k/2P4p/4P1P1/8 w - - 0 1"},
    };

    // Depth mode gives a deterministic node count; only valid for engines whose
    // search honors max_depth. MCTS ignores it and must use Time.
    enum class LimitType { Depth, Time };

    constexpr int DEFAULT_BENCH_DEPTH = 12;
    constexpr int DEFAULT_BENCH_TIME_MS = 95000;

    // Returns the total nodes searched (a deterministic signature in depth mode).
    U64 bench(const SearchCallback& search_func,
              LimitType limit_type = LimitType::Time,
              int limit_value = DEFAULT_BENCH_TIME_MS);
}
#endif // CHESS_CORE_BENCH_H