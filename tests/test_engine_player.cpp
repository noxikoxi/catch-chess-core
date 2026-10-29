#include <chrono>
#include <future>
#include <gtest/gtest.h>

#include "engine_init.h"
#include "engine_player.h"
#include "search_common.h"

using namespace std::chrono;

namespace {
    // Thinks until the time limit or a stop, then plays the first legal move.
    moves::Move stub_search(Board& b, int, const int time_ms, moves::Move) {
        const auto deadline = steady_clock::now() + milliseconds(time_ms);
        while (!search::stop_search && steady_clock::now() < deadline) {
            std::this_thread::sleep_for(milliseconds(1));
        }
        moves::MoveList list;
        moves::generate_legal_moves(b, list);
        return list.moves[0];
    }
}

class EnginePlayerTest : public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        Engine::init();
        board.reset_position();
    }
};

TEST_F(EnginePlayerTest, ReportsTheBestMove) {
    tui::EnginePlayer player(stub_search);
    std::promise<moves::Move> result;
    player.start(board, 20, 0, [&](const moves::Move m) { result.set_value(m); });

    auto future = result.get_future();
    ASSERT_EQ(future.wait_for(seconds(2)), std::future_status::ready);
    EXPECT_NE(future.get(), 0);
}

TEST_F(EnginePlayerTest, CancelStopsQuicklyAndDropsTheResult) {
    tui::EnginePlayer player(stub_search);
    std::atomic<bool> called{false};
    player.start(board, 60'000, 0, [&](moves::Move) { called = true; });
    EXPECT_TRUE(player.thinking());

    const auto t0 = steady_clock::now();
    player.cancel();
    EXPECT_LT(duration_cast<milliseconds>(steady_clock::now() - t0).count(), 500);
    EXPECT_FALSE(player.thinking());
    EXPECT_FALSE(called);
}

TEST_F(EnginePlayerTest, DestructorStopsARunningSearch) {
    const auto t0 = steady_clock::now();
    {
        tui::EnginePlayer player(stub_search);
        player.start(board, 60'000, 0, [](moves::Move) {});
    }
    EXPECT_LT(duration_cast<milliseconds>(steady_clock::now() - t0).count(), 500);
}

TEST_F(EnginePlayerTest, CancelWhenIdleIsSafe) {
    tui::EnginePlayer player(stub_search);
    player.cancel();
    player.cancel();
    EXPECT_FALSE(player.thinking());
}
