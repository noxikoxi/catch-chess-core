#include "engine_player.h"

#include <utility>

#include "search_common.h"

namespace tui {
    // Depth cap for time-limited searches; the clock ends them long before this.
    constexpr int SEARCH_DEPTH = 100;

    EnginePlayer::EnginePlayer(SearchCallback search) : search_(std::move(search)) {}

    EnginePlayer::~EnginePlayer() {
        cancel();
    }

    void EnginePlayer::start(const Board& board, const int time_ms, const moves::Move last_move, DoneCallback on_done) {
        cancel();
        cancelled_ = false;
        thinking_ = true;
        search::pondering = false;
        search::stop_search = false;

        thread_ = std::thread([this, board_copy = board, time_ms, last_move, on_done = std::move(on_done)]() mutable {
            const moves::Move best = search_(board_copy, SEARCH_DEPTH, time_ms, last_move);
            thinking_ = false;
            if (!cancelled_ && on_done) on_done(best);
        });
    }

    void EnginePlayer::cancel() {
        cancelled_ = true;
        search::stop_search = true;
        if (thread_.joinable()) thread_.join();
        thinking_ = false;
    }
}
