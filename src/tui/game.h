#ifndef CHESS_CORE_TUI_GAME_H
#define CHESS_CORE_TUI_GAME_H

#include <string>
#include <vector>

#include "board.h"
#include "moves.h"

namespace tui {
    enum class GameResult {
        Ongoing,
        WhiteWinsByMate,
        BlackWinsByMate,
        DrawByStalemate,
        DrawByRepetition,
        DrawByFiftyMoves,
        DrawByInsufficientMaterial,
    };

    [[nodiscard]] bool is_over(GameResult result);
    [[nodiscard]] std::string describe(GameResult result);

    // Rules layer for an interactive game: no UI and no engine code.
    // Requires Engine::init() to have run.
    class Game {
    public:
        Game();

        void reset();
        // `fen` must pass is_valid_fen().
        void load_fen(const std::string& fen);
        // Board layout, one king each, field syntax, and the side not to move not in check.
        [[nodiscard]] static bool is_valid_fen(const std::string& fen);

        [[nodiscard]] const Board& board() const { return board_; }
        [[nodiscard]] COLOR side_to_move() const { return static_cast<COLOR>(board_.color_to_move); }
        [[nodiscard]] const std::vector<moves::Move>& history() const { return history_; }
        [[nodiscard]] moves::Move last_move() const { return history_.empty() ? 0 : history_.back(); }
        [[nodiscard]] int start_fullmove() const { return start_fullmove_; }
        [[nodiscard]] COLOR start_color() const { return start_color_; }

        [[nodiscard]] moves::MoveList legal_moves();
        // Legal move matching from/to (promotions use `promotion`), or 0.
        [[nodiscard]] moves::Move find_move(SQUARE from, SQUARE to, PIECE_TYPE promotion = QUEEN);
        [[nodiscard]] bool is_promotion(SQUARE from, SQUARE to);

        // `move` must be legal in the current position.
        void play(moves::Move move);
        bool undo();
        // Position after the first `ply` moves of this game (ply <= history().size()).
        [[nodiscard]] Board board_at(size_t ply) const;

        [[nodiscard]] GameResult result();

    private:
        [[nodiscard]] bool insufficient_material() const;

        Board board_;
        std::vector<moves::Move> history_;
        int start_fullmove_ = 1;
        COLOR start_color_ = WHITE;
    };
}

#endif // CHESS_CORE_TUI_GAME_H
