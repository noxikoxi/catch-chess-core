#include "tui.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <iostream>
#include <map>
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
        constexpr int SIDE_WIDTH = 40;
        constexpr int MOVE_LINES = 4;
        constexpr int CANDIDATE_ROWS = 15;
        constexpr size_t MAX_COMMAND_LENGTH = 120;
        const Color COMMAND_COLOR = Color::RGB(242, 177, 52);

        int64_t now_ns() {
            return std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        }

        std::string trim(const std::string& s) {
            const auto first = s.find_first_not_of(' ');
            if (first == std::string::npos) return "";
            return s.substr(first, s.find_last_not_of(' ') - first + 1);
        }

        class TuiApp {
        public:
            explicit TuiApp(const TuiOptions& options)
                : options_(options), engine_(options.search), human_(options.play_black ? BLACK : WHITE),
                  start_fen_(options.fen) {}

            int run() {
                if (!start_fen_.empty() && !Game::is_valid_fen(start_fen_)) {
                    std::cerr << "Invalid FEN: " << start_fen_ << std::endl;
                    return 1;
                }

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
                if (start_fen_.empty()) game_.reset();
                else game_.load_fen(start_fen_);
                if (options_.new_game) options_.new_game();

                selected_ = NO_SQ;
                view_ply_ = LIVE;
                engine_stats_.clear();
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
                // The position may have changed (new game, loaded FEN) since the search started.
                if (game_.board().hash() != searched_hash || move == 0) return;
                bool legal = false;
                for (const auto m : game_.legal_moves()) legal |= m == move;
                if (!legal) return;
                {
                    // The search's final report is in by now: it runs before the done callback.
                    std::lock_guard lock(info_mutex_);
                    if (has_info_ && !info_.root_moves.empty()) {
                        engine_stats_[static_cast<int>(game_.history().size())] = {info_.root_moves, move};
                    }
                }
                game_.play(move);
                after_move();
            }

            // "12." for White's move at this ply, "12..." for Black's.
            [[nodiscard]] std::string move_number_label(const int ply) const {
                const int offset = ply + (game_.start_color() == BLACK ? 1 : 0);
                return std::to_string(game_.start_fullmove() + offset / 2) + (offset % 2 == 0 ? "." : "...");
            }

            void after_move() {
                selected_ = NO_SQ;
                const GameResult result = game_.result();
                message_ = is_over(result) ? describe(result) : "";
            }

            void play_human_move(const moves::Move move) {
                game_.play(move);
                cursor_ = moves::get_to(move);
                after_move();
                maybe_start_engine();
            }

            void try_move(const int from, const int to, const PIECE_TYPE promotion) {
                const moves::Move move = game_.find_move(static_cast<SQUARE>(from), static_cast<SQUARE>(to), promotion);
                if (move == 0) {
                    message_ = "Illegal move";
                    return;
                }
                play_human_move(move);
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
                if (viewing_history()) {
                    message_ = HISTORY_HINT;
                    return;
                }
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

            [[nodiscard]] bool viewing_history() const { return view_ply_ != LIVE; }

            // Browsing only shows earlier positions; the game itself is untouched.
            void history_back() {
                const int plies = static_cast<int>(game_.history().size());
                if (plies == 0) return;
                selected_ = NO_SQ;
                clear_promotion();
                message_.clear();
                view_ply_ = viewing_history() ? std::max(0, view_ply_ - 1) : plies - 1;
            }

            void history_forward() {
                if (!viewing_history()) return;
                message_.clear();
                if (++view_ply_ >= static_cast<int>(game_.history().size())) view_ply_ = LIVE;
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

            // ":e2e4", ":e7e8q", ":fen <FEN>" (no FEN: standard start), ":new".
            void execute(const std::string& input) {
                const std::string command = trim(input);
                if (command.empty()) return;

                if (command == "fen" || command.rfind("fen ", 0) == 0) {
                    const std::string fen = command.size() > 3 ? trim(command.substr(4)) : "";
                    if (!fen.empty() && !Game::is_valid_fen(fen)) {
                        message_ = "Invalid FEN";
                        return;
                    }
                    start_fen_ = fen;
                    new_game();
                    message_ = fen.empty() ? "Standard starting position" : "Position loaded";
                    return;
                }
                if (command == "new") {
                    new_game();
                    return;
                }

                if (viewing_history()) {
                    message_ = HISTORY_HINT;
                    return;
                }
                if (!humans_turn()) {
                    const GameResult result = game_.result();
                    message_ = is_over(result) ? describe(result) : "Wait for the engine's move";
                    return;
                }
                std::string move = command;
                std::ranges::transform(move, move.begin(), [](const unsigned char c) { return std::tolower(c); });
                Board copy = game_.board();
                const moves::Move parsed = moves::parse_string_to_move(copy, move);
                if (parsed == 0) {
                    message_ = "Illegal move: " + command + " (use e2e4, e7e8q)";
                    return;
                }
                clear_promotion();
                play_human_move(parsed);
            }

            bool handle_command_key(const Event& e) {
                if (e == Event::Escape) {
                    command_mode_ = false;
                } else if (e == Event::Return) {
                    command_mode_ = false;
                    execute(command_);
                } else if (e == Event::Backspace) {
                    if (command_.empty()) command_mode_ = false;
                    else command_.pop_back();
                } else if (e.is_character() && command_.size() < MAX_COMMAND_LENGTH) {
                    command_ += e.character();
                }
                return true;
            }

            bool handle(const Event& e) {
                if (e == Event::Custom) return true;
                if (command_mode_) return handle_command_key(e);

                if (e == Event::Character(':')) {
                    command_mode_ = true;
                    command_.clear();
                    message_.clear();
                    return true;
                }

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
                const auto key = [&e](const char c) {
                    return e == Event::Character(c) || e == Event::Character(static_cast<char>(std::toupper(c)));
                };
                if (e == Event::ArrowUp || key('w')) { move_cursor(-1, 0); return true; }
                if (e == Event::ArrowDown || key('s')) { move_cursor(1, 0); return true; }
                if (e == Event::ArrowLeft || key('a')) { move_cursor(0, -1); return true; }
                if (e == Event::ArrowRight || key('d')) { move_cursor(0, 1); return true; }
                if (e == Event::Return || e == Event::Character(' ')) { activate(cursor_); return true; }
                if (e == Event::Escape) { selected_ = NO_SQ; message_.clear(); return true; }
                if (e == Event::Character('+') || e == Event::Character('=')) { scale_ = std::min(scale_ + 1, MAX_SCALE); return true; }
                if (e == Event::Character('-')) { scale_ = std::max(scale_ - 1, 0); return true; }
                if (key('u')) { history_back(); return true; }
                if (key('i')) { history_forward(); return true; }
                if (e == Event::Character('f')) { flipped_ = !flipped_; return true; }
                if (e == Event::Character('n')) { new_game(); return true; }
                return false;
            }

            Element render() {
                const auto& history = game_.history();
                const Board shown = viewing_history() ? game_.board_at(view_ply_) : game_.board();
                BoardView board;
                board.board = &shown;
                board.scale = scale_;
                board.flipped = flipped_;
                board.ascii = options_.ascii;
                board.cursor = cursor_;
                board.selected = viewing_history() ? NO_SQ : selected_;
                board.targets = viewing_history() ? 0 : targets_of(selected_);
                board.last_move = viewing_history() ? (view_ply_ > 0 ? history[view_ply_ - 1] : 0) : game_.last_move();
                board.check_square = shown.is_in_check() ? shown.king_sq[shown.color_to_move] : NO_SQ;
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
                if (status.empty() && viewing_history()) {
                    status = "History: position after " + std::to_string(view_ply_) + " of " +
                             std::to_string(history.size()) + " half-moves  (u back, i forward)";
                } else if (status.empty()) {
                    const GameResult result = game_.result();
                    if (is_over(result)) status = describe(result);
                    else if (game_.side_to_move() == human_) status = std::string("Your move (") + (human_ == WHITE ? "White" : "Black") + ")";
                    else status = options_.engine_name + " is thinking...";
                }

                // Candidate moves (MCTS only): live while thinking, then frozen for the last engine move;
                // when browsing history, the view behind that position's move, with the board tinted.
                Elements right_column = {engine_panel(engine)};
                const auto browsed = viewing_history() ? engine_stats_.find(view_ply_) : engine_stats_.end();
                if (browsed != engine_stats_.end()) {
                    board.heat = move_heat(browsed->second.root_moves);
                    right_column.push_back(candidates_panel("Engine's view at " + move_number_label(browsed->first),
                                                            browsed->second.root_moves, browsed->second.played,
                                                            CANDIDATE_ROWS));
                } else if (engine.thinking && engine.has_info && !engine.info.root_moves.empty()) {
                    right_column.push_back(candidates_panel("Candidate moves (live)", engine.info.root_moves, 0,
                                                            CANDIDATE_ROWS));
                } else if (!viewing_history() && !engine_stats_.empty()) {
                    const auto& [ply, last] = *engine_stats_.rbegin();
                    right_column.push_back(candidates_panel("Engine's view at " + move_number_label(ply),
                                                            last.root_moves, last.played, CANDIDATE_ROWS));
                }
                right_column.push_back(filler());
                const Element right = vbox(std::move(right_column)) | size(WIDTH, EQUAL, SIDE_WIDTH);

                const int inner_width = board_width(scale_);
                const Element left = vbox({
                    window(text(" CatchMate ") | bold, board_view(board)),
                    window(text(" Moves ") | bold,
                           move_text(game_.history(), game_.start_fullmove(), game_.start_color(), inner_width, MOVE_LINES))
                        | size(WIDTH, EQUAL, inner_width + 2),
                });

                const Element bottom = command_mode_
                    ? text(" :" + command_ + "_") | bold | color(COMMAND_COLOR)
                    : text(" WASD/arrows move  Enter/Space/click select  u/i history back/forward  : move or fen  +/- size  f flip  n new  q quit") | dim;

                return vbox({
                    hbox({left, right, filler()}),
                    text(" " + status) | bold,
                    bottom,
                });
            }

            const TuiOptions& options_;
            Game game_;
            EnginePlayer engine_;
            COLOR human_;
            std::string start_fen_;
            App* app_ = nullptr;

            struct EngineStats {
                std::vector<search::RootMove> root_moves;
                moves::Move played = 0;
            };
            // Keyed by the ply the engine moved at (number of moves played before it).
            std::map<int, EngineStats> engine_stats_;

            static constexpr int LIVE = -1;
            static constexpr const char* HISTORY_HINT = "Viewing history - press i to return to the game";

            int scale_ = 0;
            int view_ply_ = LIVE;
            int cursor_ = E2;
            int selected_ = NO_SQ;
            int pending_from_ = NO_SQ;
            int pending_to_ = NO_SQ;
            bool flipped_ = false;
            bool command_mode_ = false;
            std::string command_;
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
