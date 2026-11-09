#ifndef CHESS_CORE_TUI_VIEW_H
#define CHESS_CORE_TUI_VIEW_H

#include <array>
#include <string>
#include <vector>

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/box.hpp>

#include "board.h"
#include "search_common.h"

namespace tui {
    struct SquareSize {
        int width;
        int height;
    };

    constexpr int MAX_SCALE = 2;
    // Terminal cells are about twice as tall as wide: 3x1, 5x2, 7x3 characters.
    [[nodiscard]] SquareSize square_size(int scale);
    // Size of board_view() including rank and file labels.
    [[nodiscard]] int board_width(int scale);
    [[nodiscard]] int board_height(int scale);

    struct BoardView {
        const Board* board = nullptr;
        int scale = 0;
        bool flipped = false;
        bool ascii = false;
        int cursor = NO_SQ;
        int selected = NO_SQ;
        U64 targets = 0;
        moves::Move last_move = 0;
        int check_square = NO_SQ;
        // 0..1 per square: tints squares an engine considered moving to.
        std::array<float, 64> heat{};
        // Filled in during rendering so mouse clicks can be mapped to squares.
        std::array<ftxui::Box, 64>* square_boxes = nullptr;
    };

    struct EngineView {
        std::string name;
        COLOR engine_color = BLACK;
        bool thinking = false;
        bool has_info = false;
        search::SearchInfo info;
    };

    [[nodiscard]] ftxui::Element board_view(const BoardView& view);
    [[nodiscard]] ftxui::Element engine_panel(const EngineView& view);
    // Root moves ranked by visit share with bars, `played` marked; at most `max_rows` moves.
    [[nodiscard]] ftxui::Element candidates_panel(const std::string& title,
                                                  const std::vector<search::RootMove>& root_moves,
                                                  moves::Move played, int max_rows);
    // Heat per destination square, scaled so the top move is 1.
    [[nodiscard]] std::array<float, 64> move_heat(const std::vector<search::RootMove>& root_moves);

    // Moves wrapped to `width`, always exactly `lines` lines tall, showing the latest moves.
    [[nodiscard]] ftxui::Element move_text(const std::vector<moves::Move>& history, int start_fullmove,
                                           COLOR start_color, int width, int lines);
}

#endif // CHESS_CORE_TUI_VIEW_H
