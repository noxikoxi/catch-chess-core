#ifndef CHESS_CORE_TUI_TUI_H
#define CHESS_CORE_TUI_TUI_H

#include <functional>
#include <string>

#include "uci.h"

namespace tui {
    struct TuiOptions {
        std::string engine_name = "Engine";
        SearchCallback search;
        // Clears engine state (TT, history); called with no search running.
        std::function<void()> new_game;
        int think_time_ms = 1000;
        bool play_black = false;
        bool ascii = false;
        // Empty: the standard starting position.
        std::string fen;
    };

    // Plays a game against the engine in the terminal. Requires Engine::init().
    int run_tui(const TuiOptions& options);
}

#endif // CHESS_CORE_TUI_TUI_H
