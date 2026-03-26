#ifndef CHESSENGINE_BENCH_H
#define CHESSENGINE_BENCH_H
#include <string>
#include <vector>
#include "uci.h"

namespace benchmark {
    const std::vector<std::pair<std::string, std::string>> BENCH_POSITIONS = {
        {"Startpos", "startpos"},
        {"Kiwiete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -"},
        {"Middlegame", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"},
        {"Endgame", "8/2p1p3/P2p4/KP5r/1R3p1k/2P4p/4P1P1/8 w - - 0 1"},
    };

    void bench(const SearchCallback& search_func, int max_time = 95000);
}
#endif // CHESSENGINE_BENCH_H