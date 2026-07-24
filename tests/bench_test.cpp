#include <chrono>
#include <gtest/gtest.h>
#include "bench.h"
#include "engine_init.h"
#include "moves.h"
#include "perft.h"
#include "search_common.h"

// Perft-backed search so the core (which injects no real search) can exercise
// the bench command: iterative-deepen perft up to `depth`, stopping on the time
// budget, and publish the node count through the search globals bench reads.
static moves::Move perft_search(const Board& board, const int depth, const int max_time, moves::Move) {
    const auto start = std::chrono::steady_clock::now();
    Perft p(board);
    U64 nodes = 0;
    int reached = 0;
    for (int d = 1; d <= depth; ++d) {
        nodes = p.perft(d);
        reached = d;
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start).count();
        if (elapsed >= max_time) break;
    }
    search::nodes = nodes;
    search::max_seldepth = reached;
    return 0;
}

class BenchTest : public ::testing::Test {
protected:
    void SetUp() override { Engine::init(); }
};

TEST_F(BenchTest, DepthModeIsDeterministic) {
    const U64 first = benchmark::bench(perft_search, benchmark::LimitType::Depth, 4);
    const U64 second = benchmark::bench(perft_search, benchmark::LimitType::Depth, 4);
    EXPECT_GT(first, 0u);
    EXPECT_EQ(first, second);
}

TEST_F(BenchTest, TimeModeRuns) {
    const U64 nodes = benchmark::bench(perft_search, benchmark::LimitType::Time, 50);
    EXPECT_GT(nodes, 0u);
}
