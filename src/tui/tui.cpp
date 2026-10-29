#include "tui.h"

#include <array>
#include <atomic>
#include <chrono>
#include <mutex>

#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>

#include "engine_player.h"
#include "game.h"
#include "search_common.h"
#include "view.h"

namespace tui {
    using namespace ftxui;

    namespace {
        constexpr int64_t REDRAW_INTERVAL_NS = 66'000'000; // ~15 redraws per second
        constexpr int MOVE_LIST_ROWS = 14;

        int64_t now_ns() {
            return std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        }

        class TuiApp {
        public:
            explicit TuiApp(const TuiOptions& options)
                : options_(options), engine_(options.search), human_(options.play_black ? BLACK : WHITE) {}

            int run() {
                App app = App::Fullscreen();
                app.TrackMouse(true);
                app_ = &app;

                search::on_info = [this](const search::SearchInfo& info) {
                    {
                        std::lock_guard lock(info_mutex_);
                        info_ = info;
                        has_info_ = true;
                    }
                    const int64_t now = now_ns();
                    if (now - last_redraw_ns_.load() >= REDRAW_INTERVAL_NS) {
                        last_redraw_ns_ = now;
                        app_->PostEvent(Event::Custom);
                    }
                };

                new_game();
                const auto view = Renderer([this] { return render(); });
                app.Loop(CatchEvent(view, [this](const Event& e) { return handle(e); }));

                engine_.cancel();
                search::on_info = nullptr;
                app_ = nullptr;
                return 0;
            }

        private:
            void new_game() {
                engine_.cancel();
                if (options_.fen.empty()) game_.reset();
                else game_.load_fen(options_.fen);
                if (options_.new_game) options_.new_game();

                selected_ = NO_SQ;
                clear_promotion();
                message_.clear();
                flipped_ = human_ == BLACK;
                cursor_ = human_ == WHITE ? E2 : E7;
                {
                    std::lock_guard lock(info_mutex_);
                    has_info_ = false;
                }
                maybe_start_engine();
            }

            [[nodiscard]] bool humans_turn() {
                return !is_over(game_.result()) && game_.side_to_move() == human_ && !engine_.thinking();
            }

            void maybe_start_engine() {
                if (is_over(game_.result()) || game_.side_to_move() == human_) return;
                {
                    std::lock_guard lock(info_mutex_);
                    has_info_ = false;
                }
                const U64 hash = game_.board().hash();
                engine_.start(game_.board(), options_.think_time_ms, game_.last_move(),
                              [this, hash](const moves::Move move) {
                                  app_->Post([this, hash, move] { apply_engine_move(hash, move); });
                                  app_->PostEvent(Event::Custom);
                              });
            }

            void apply_engine_move(const U64 searched_hash, const moves::Move move) {
                // The position may have changed (undo, new game) since the search started.
                if (game_.board().hash() != searched_hash || move == 0) return;
                bool legal = false;
                for (const auto m : game_.legal_moves()) legal |= m == move;
                if (!legal) return;
                game_.play(move);
                after_move();
            }

            void after_move() {
                selected_ = NO_SQ;
                const GameResult result = game_.result();
                message_ = is_over(result) ? describe(result) : "";
            }

            void try_move(const int from, const int to, const PIECE_TYPE promotion) {
                const moves::Move move = game_.find_move(static_cast<SQUARE>(from), static_cast<SQUARE>(to), promotion);
                if (move == 0) {
                    message_ = "Illegal move";
                    return;
                }
                game_.play(move);
                after_move();
                maybe_start_engine();
            }

            [[nodiscard]] bool owns_piece(const int sq) const {
                const Board& b = game_.board();
                return b.get_piece_board()[sq] != NO_PIECE && b.get_color_at_sq(static_cast<SQUARE>(sq)) == human_;
            }

            [[nodiscard]] U64 targets_of(const int from) {
                U64 targets = 0;
                if (from == NO_SQ) return targets;
                for (const auto m : game_.legal_moves()) {
                    if (moves::get_from(m) == from) targets |= 1ULL << moves::get_to(m);
                }
                return targets;
            }

            void activate(const int sq) {
                if (!humans_turn() || pending_from_ != NO_SQ) return;
                message_.clear();

                if (owns_piece(sq)) {
                    selected_ = (sq == selected_ || targets_of(sq) == 0) ? NO_SQ : sq;
                    return;
                }
                if (selected_ == NO_SQ) return;

                if (game_.is_promotion(static_cast<SQUARE>(selected_), static_cast<SQUARE>(sq))) {
                    pending_from_ = selected_;
                    pending_to_ = sq;
                    message_ = "Promote to: (q)ueen  (r)ook  (b)ishop  k(n)ight   Esc cancels";
                    return;
                }
                try_move(selected_, sq, QUEEN);
            }

            void clear_promotion() {
                pending_from_ = NO_SQ;
                pending_to_ = NO_SQ;
            }

            void undo() {
                engine_.cancel();
                clear_promotion();
                selected_ = NO_SQ;
                message_.clear();
                // Take back the engine's reply and your move, or only your move if
                // the engine had not answered yet.
                if (game_.side_to_move() == human_) {
                    if (game_.history().size() >= 2) {
                        game_.undo();
                        game_.undo();
                    }
                } else {
                    game_.undo();
                }
                maybe_start_engine();
            }

            void move_cursor(const int down, const int right) {
                int row = flipped_ ? cursor_ / 8 : 7 - cursor_ / 8;
                int col = flipped_ ? 7 - cursor_ % 8 : cursor_ % 8;
                row = std::clamp(row + down, 0, 7);
                col = std::clamp(col + right, 0, 7);
                const int rank = flipped_ ? row : 7 - row;
                const int file = flipped_ ? 7 - col : col;
                cursor_ = rank * 8 + file;
            }

            bool handle(const Event& e) {
                if (e == Event::Custom) return true;

                if (pending_from_ != NO_SQ) {
                    static const std::pair<char, PIECE_TYPE> choices[] = {
                        {'q', QUEEN}, {'r', ROOK}, {'b', BISHOP}, {'n', KNIGHT}};
                    for (const auto& [key, piece] : choices) {
                        if (e == Event::Character(key)) {
                            const int from = pending_from_, to = pending_to_;
                            clear_promotion();
                            try_move(from, to, piece);
                            return true;
                        }
                    }
                    if (e == Event::Escape) {
                        clear_promotion();
                        message_.clear();
                    }
                    return true;
                }

                if (e.is_mouse()) {
                    const Mouse& m = const_cast<Event&>(e).mouse();
                    if (m.button == Mouse::Left && m.motion == Mouse::Pressed) {
                        for (int sq = 0; sq < 64; ++sq) {
                            if (boxes_[sq].Contain(m.x, m.y)) {
                                cursor_ = sq;
                                activate(sq);
                                return true;
                            }
                        }
                    }
                    return false;
                }

                if (e == Event::Character('q')) {
                    engine_.cancel();
                    app_->Exit();
                    return true;
                }
                if (e == Event::ArrowUp || e == Event::Character('k')) { move_cursor(-1, 0); return true; }
                if (e == Event::ArrowDown || e == Event::Character('j')) { move_cursor(1, 0); return true; }
                if (e == Event::ArrowLeft || e == Event::Character('h')) { move_cursor(0, -1); return true; }
                if (e == Event::ArrowRight || e == Event::Character('l')) { move_cursor(0, 1); return true; }
                if (e == Event::Return || e == Event::Character(' ')) { activate(cursor_); return true; }
                if (e == Event::Escape) { selected_ = NO_SQ; message_.clear(); return true; }
                if (e == Event::Character('u')) { undo(); return true; }
                if (e == Event::Character('f')) { flipped_ = !flipped_; return true; }
                if (e == Event::Character('n')) { new_game(); return true; }
                return false;
            }

            Element render() {
                const Board& b = game_.board();
                BoardView board;
                board.board = &b;
                board.flipped = flipped_;
                board.ascii = options_.ascii;
                board.cursor = cursor_;
                board.selected = selected_;
                board.targets = targets_of(selected_);
                board.last_move = game_.last_move();
                board.check_square = b.is_in_check() ? b.king_sq[b.color_to_move] : NO_SQ;
                board.square_boxes = &boxes_;

                EngineView engine;
                engine.name = options_.engine_name;
                engine.engine_color = static_cast<COLOR>(human_ ^ 1);
                engine.thinking = engine_.thinking();
                {
                    std::lock_guard lock(info_mutex_);
                    engine.has_info = has_info_;
                    engine.info = info_;
                }

                std::string status = message_;
                if (status.empty()) {
                    const GameResult result = game_.result();
                    if (is_over(result)) status = describe(result);
                    else if (game_.side_to_move() == human_) status = std::string("Your move (") + (human_ == WHITE ? "White" : "Black") + ")";
                    else status = options_.engine_name + " is thinking...";
                }

                const Element side = vbox({
                    engine_panel(engine),
                    window(text(" Moves ") | bold,
                           move_list(game_.history(), game_.start_fullmove(), game_.start_color(), MOVE_LIST_ROWS)) | flex,
                }) | size(WIDTH, EQUAL, 40);

                return vbox({
                    hbox({window(text(" CatchMate ") | bold, board_view(board)), side}),
                    text(" " + status) | bold,
                    text(" arrows/hjkl move   Enter/Space or click select   u undo   f flip   n new game   q quit") | dim,
                });
            }

            const TuiOptions& options_;
            Game game_;
            EnginePlayer engine_;
            COLOR human_;
            App* app_ = nullptr;

            int cursor_ = E2;
            int selected_ = NO_SQ;
            int pending_from_ = NO_SQ;
            int pending_to_ = NO_SQ;
            bool flipped_ = false;
            std::string message_;
            std::array<Box, 64> boxes_{};

            std::mutex info_mutex_;
            search::SearchInfo info_;
            bool has_info_ = false;
            std::atomic<int64_t> last_redraw_ns_{0};
        };
    }

    int run_tui(const TuiOptions& options) {
        TuiApp app(options);
        return app.run();
    }
}
