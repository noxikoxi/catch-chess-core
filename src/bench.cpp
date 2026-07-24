#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include "bench.h"
#include "search_common.h"
#include "board.h"

namespace benchmark {
    U64 bench(const SearchCallback& search_func, const LimitType limit_type, const int limit_value) {
        auto b = Board();

        const bool depth_mode = limit_type == LimitType::Depth;
        // Whichever limit is unused is opened wide: a huge depth is capped internally, a huge time never fires.
        const int depth_arg = depth_mode ? limit_value : 999;
        const int time_arg = depth_mode ? std::numeric_limits<int>::max() : limit_value;

        if (depth_mode) std::cout << "Depth limit: " << limit_value << std::endl;
        else std::cout << "Time limit: " << limit_value << " ms" << std::endl;

        U64 total_nodes = 0;
        long long total_ms = 0;
        int max_seldepth = 0;

        for (const auto& [name, fen] : BENCH_POSITIONS) {
            std::cout << "Benchmarking: " << name << "..." << std::endl;
            if (fen == "startpos") b.reset_position();
            else b.load_fen_position(fen);

            const auto start = std::chrono::steady_clock::now();
            const auto best_move = search_func(b, depth_arg, time_arg, 0);
            const long long elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start).count();

            const auto nps = search::nodes * 1000 / static_cast<U64>(std::max<long long>(1, elapsed));
            std::cout << "\n=================================" << std::endl;
            std::cout << "Nodes: " << search::nodes << std::endl;
            std::cout << "Time: " << elapsed << " ms" << std::endl;
            std::cout << "NPS: " << nps << std::endl;
            std::cout << "Seldepth: " << search::max_seldepth << std::endl;
            std::cout << "Best Move: " << moves::to_string(best_move) << std::endl;
            std::cout << "=================================" << std::endl;

            total_nodes += search::nodes;
            total_ms += elapsed;
            max_seldepth = std::max(max_seldepth, search::max_seldepth);
        }

        std::cout << "\n=================================" << std::endl;
        std::cout << "TOTAL STATS" << std::endl;
        std::cout << "Nodes searched: " << total_nodes << std::endl;
        std::cout << "Total time: " << total_ms << " ms" << std::endl;
        std::cout << "Overall NPS: " << total_nodes * 1000 / static_cast<U64>(std::max<long long>(1, total_ms)) << std::endl;
        std::cout << "Max seldepth: " << max_seldepth << std::endl;
        std::cout << "=================================" << std::endl;

        return total_nodes;
    }
}
