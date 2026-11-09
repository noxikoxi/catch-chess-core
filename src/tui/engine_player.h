#ifndef CHESS_CORE_TUI_ENGINE_PLAYER_H
#define CHESS_CORE_TUI_ENGINE_PLAYER_H

#include <atomic>
#include <functional>
#include <thread>

#include "board.h"
#include "uci.h"

namespace tui {
    // Runs an engine search on a background thread.
    class EnginePlayer {
    public:
        using DoneCallback = std::function<void(moves::Move)>;

        explicit EnginePlayer(SearchCallback search);
        ~EnginePlayer();
        EnginePlayer(const EnginePlayer&) = delete;
        EnginePlayer& operator=(const EnginePlayer&) = delete;

        // Searches a copy of `board`. `on_done` runs on the search thread,
        // unless the search is cancelled first.
        void start(const Board& board, int time_ms, moves::Move last_move, DoneCallback on_done);
        // Stops the search and drops its result. Safe to call when idle.
        void cancel();
        [[nodiscard]] bool thinking() const { return thinking_; }

    private:
        SearchCallback search_;
        std::thread thread_;
        std::atomic<bool> thinking_{false};
        std::atomic<bool> cancelled_{false};
    };
}

#endif // CHESS_CORE_TUI_ENGINE_PLAYER_H
