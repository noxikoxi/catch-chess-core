#include <chrono>
#include <iostream>
#include "bench.h"
#include "search_common.h"
#include "board.h"

namespace benchmark {
    void bench(const SearchCallback& search_func, const int max_time) {
        auto b = Board();
        std::cout << "Time limit set for: " << max_time << " ms" << std::endl;

        const auto bench_positions_count = BENCH_POSITIONS.size();

        // Average stats
        U64 avg_nodes = 0;
        double avg_nps = 0.0;
        int avg_seldepth = 0;

        for (const auto& [name, fen] : BENCH_POSITIONS) {
            std::cout << "Benchmarking: " << name << "..." << std::endl;
            if (fen == "startpos") b.reset_position();
            else b.load_fen_position(fen);

            const auto best_move = search_func(b, 999, max_time, 0);

            const auto nps = search::nodes * 1000 / max_time;
            std::cout << "\n=================================" << std::endl;
            std::cout << "Final Nodes: " << search::nodes << std::endl;
            std::cout << "Overall NPS: " << nps << std::endl;
            std::cout << "Seldepth: " << search::max_seldepth << std::endl;
            std::cout << "Best Move: " << moves::to_string(best_move) << std::endl;
            std::cout << "=================================" << std::endl;

            avg_nodes += search::nodes / bench_positions_count;
            avg_nps += nps / bench_positions_count;
            avg_seldepth += search::max_seldepth / bench_positions_count;
        }
        std::cout << "\n=================================" << std::endl;
        std::cout << "TOTAL AVERAGE STATS" << std::endl;
        std::cout << "Average Nodes: " << avg_nodes << std::endl;
        std::cout << "Average NPS: " << avg_nps << std::endl;
        std::cout << "Average Seldepth: " << avg_seldepth << std::endl;
    }
}
