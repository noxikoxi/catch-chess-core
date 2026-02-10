#include <chrono>
#include <iostream>
#include "bench.h"
#include "search.h"
#include "board.h"

namespace benchmark {
    void bench(const int max_time) {
        auto b = Board();
        std::cout << "Time limit set for: " << max_time << " ms" << std::endl;
        for (const auto& [name, fen] : BENCH_POSITIONS) {
            std::cout << "Benchmarking: " << name << "..." << std::endl;
            if (fen == "startpos") b.reset_position();
            else b.load_fen_position(fen);

            const auto best_move = search::find_best_move(b, 999, max_time);

            std::cout << "\n=================================" << std::endl;
            std::cout << "Final Nodes: " << search::nodes << std::endl;
            std::cout << "Overall NPS: " << search::nodes / max_time * 1000 << std::endl;
            std::cout << "Seldepth: " << search::max_seldepth << std::endl;
            std::cout << "Best Move: " << moves::to_string(best_move) << std::endl;
            std::cout << "=================================" << std::endl;
        }
    }
}
