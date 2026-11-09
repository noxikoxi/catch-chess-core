#include "view.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace tui {
    using namespace ftxui;

    namespace {
        const Color LIGHT_SQUARE = Color::RGB(154, 166, 189);
        const Color DARK_SQUARE = Color::RGB(111, 122, 145);
        const Color LAST_MOVE_LIGHT = Color::RGB(196, 184, 120);
        const Color LAST_MOVE_DARK = Color::RGB(160, 148, 92);
        const Color SELECTED = Color::RGB(242, 177, 52);
        const Color CHECK = Color::RGB(217, 68, 59);
        const Color CAPTURE_TARGET = Color::RGB(192, 106, 92);
        const Color WHITE_PIECE = Color::RGB(255, 255, 255);
        const Color BLACK_PIECE = Color::RGB(15, 18, 38);
        const Color TARGET_DOT = Color::RGB(29, 35, 64);
        const Color CURSOR = Color::RGB(242, 177, 52);
        const Color HEAT = Color::RGB(95, 179, 107);
        const Color PLAYED = Color::RGB(242, 177, 52);

        std::string piece_glyph(const PIECE_TYPE type, const COLOR color, const bool ascii) {
            static const char* const unicode[] = {"♟", "♞", "♝", "♜", "♛", "♚"};
            static const char letters[] = {'p', 'n', 'b', 'r', 'q', 'k'};
            if (!ascii) return unicode[type];
            const char c = letters[type];
            return std::string(1, color == WHITE ? static_cast<char>(c - 'a' + 'A') : c);
        }

        Element square(const BoardView& v, const int sq) {
            const Board& b = *v.board;
            const PIECE_TYPE type = b.get_piece_board()[sq];
            const bool occupied = type != NO_PIECE;
            const bool light = (sq / 8 + sq % 8) % 2 == 1;
            const bool is_target = (v.targets >> sq) & 1ULL;
            const bool in_last_move = v.last_move != 0 &&
                (moves::get_from(v.last_move) == sq || moves::get_to(v.last_move) == sq);

            Color background = light ? LIGHT_SQUARE : DARK_SQUARE;
            if (in_last_move) background = light ? LAST_MOVE_LIGHT : LAST_MOVE_DARK;
            if (v.heat[sq] > 0) background = Color::Interpolate(0.25f + 0.65f * v.heat[sq], background, HEAT);
            if (is_target && occupied) background = CAPTURE_TARGET;
            if (sq == v.selected) background = SELECTED;
            if (sq == v.check_square) background = CHECK;

            Element glyph;
            if (occupied) {
                const COLOR color = b.get_color_at_sq(static_cast<SQUARE>(sq));
                glyph = text(piece_glyph(type, color, v.ascii)) | bold |
                        ftxui::color(color == WHITE ? WHITE_PIECE : BLACK_PIECE);
            } else if (is_target) {
                glyph = text("•") | ftxui::color(TARGET_DOT);
            } else {
                glyph = text(" ");
            }

            const bool cursor = sq == v.cursor;
            Element left = text(cursor ? "[" : " ");
            Element right = text(cursor ? "]" : " ");
            if (cursor) {
                left = left | bold | ftxui::color(CURSOR);
                right = right | bold | ftxui::color(CURSOR);
            }

            const auto [width, height] = square_size(v.scale);
            const int pad_left = (width - 3) / 2;
            const int pad_right = width - 3 - pad_left;
            Elements lines;
            for (int row = 0; row < height; ++row) {
                if (row == height / 2) {
                    lines.push_back(hbox({text(std::string(pad_left, ' ')), left, glyph, right,
                                          text(std::string(pad_right, ' '))}));
                } else {
                    lines.push_back(text(std::string(width, ' ')));
                }
            }

            Element cell = vbox(std::move(lines)) | bgcolor(background);
            if (v.square_boxes) cell = cell | reflect((*v.square_boxes)[sq]);
            return cell;
        }

        Element rank_label(const int rank, const int height) {
            Elements lines;
            for (int row = 0; row < height; ++row) {
                lines.push_back(text(row == height / 2 ? std::to_string(rank + 1) + " " : "  "));
            }
            return vbox(std::move(lines)) | dim;
        }

        std::string format_count(const U64 n) {
            char buf[32];
            if (n < 1'000) std::snprintf(buf, sizeof buf, "%llu", static_cast<unsigned long long>(n));
            else if (n < 1'000'000) std::snprintf(buf, sizeof buf, "%.1fk", n / 1e3);
            else if (n < 1'000'000'000) std::snprintf(buf, sizeof buf, "%.1fM", n / 1e6);
            else std::snprintf(buf, sizeof buf, "%.1fB", n / 1e9);
            return buf;
        }

        Element labelled(const std::string& label, Element value) {
            return hbox({text(label) | dim | size(WIDTH, EQUAL, 7), std::move(value)});
        }
    }

    SquareSize square_size(const int scale) {
        static constexpr SquareSize sizes[] = {{3, 1}, {5, 2}, {7, 3}};
        return sizes[std::clamp(scale, 0, MAX_SCALE)];
    }

    int board_width(const int scale) {
        return 2 + 8 * square_size(scale).width;
    }

    int board_height(const int scale) {
        return 8 * square_size(scale).height + 1;
    }

    Element board_view(const BoardView& v) {
        const auto [width, height] = square_size(v.scale);
        Elements rows;
        for (int display_row = 0; display_row < 8; ++display_row) {
            const int rank = v.flipped ? display_row : 7 - display_row;
            Elements cells = {rank_label(rank, height)};
            for (int display_col = 0; display_col < 8; ++display_col) {
                const int file = v.flipped ? 7 - display_col : display_col;
                cells.push_back(square(v, rank * 8 + file));
            }
            rows.push_back(hbox(std::move(cells)));
        }

        std::string files = "  ";
        const int pad_left = (width - 1) / 2;
        for (int display_col = 0; display_col < 8; ++display_col) {
            const int file = v.flipped ? 7 - display_col : display_col;
            files += std::string(pad_left, ' ') + static_cast<char>('a' + file) +
                     std::string(width - 1 - pad_left, ' ');
        }
        rows.push_back(text(files) | dim);
        return vbox(std::move(rows));
    }

    Element engine_panel(const EngineView& v) {
        Elements lines;
        lines.push_back(text(v.thinking ? "Thinking..." : "Waiting for your move") |
                        (v.thinking ? bold : dim));

        if (v.has_info) {
            const auto& i = v.info;
            const int sign = v.engine_color == WHITE ? 1 : -1;

            std::string eval;
            double white_share;
            if (i.mate_in != 0) {
                const int mate = i.mate_in * sign;
                eval = std::string(mate > 0 ? "#" : "#-") + std::to_string(std::abs(mate));
                white_share = mate > 0 ? 1.0 : 0.0;
            } else {
                const int white_cp = i.score_cp * sign;
                char buf[16];
                std::snprintf(buf, sizeof buf, "%+.2f", white_cp / 100.0);
                eval = buf;
                white_share = 1.0 / (1.0 + std::exp(-white_cp / 250.0));
            }

            std::string pv;
            for (size_t k = 0; k < i.pv.size() && k < 8; ++k) {
                pv += moves::to_string(i.pv[k], true) + " ";
            }

            lines.push_back(labelled("Depth", text(std::to_string(i.depth) + "/" + std::to_string(i.seldepth))));
            lines.push_back(labelled("Eval", text(eval) | bold));
            lines.push_back(hbox({text("White ") | dim,
                                  gauge(static_cast<float>(white_share)) | ftxui::color(WHITE_PIECE) |
                                      bgcolor(BLACK_PIECE) | flex,
                                  text(" Black") | dim}));
            lines.push_back(labelled("Nodes", text(format_count(i.nodes) + "  (" + format_count(i.nps) + "/s)")));
            lines.push_back(labelled("PV", text(pv)));
        }

        return window(text(" " + v.name + " ") | bold, vbox(std::move(lines)));
    }

    Element candidates_panel(const std::string& title, const std::vector<search::RootMove>& root_moves,
                             const moves::Move played, const int max_rows) {
        float top_share = 0;
        for (const auto& m : root_moves) top_share = std::max(top_share, m.share);

        Elements lines = {text("  move     share  visits      Q") | dim};
        // Unvisited moves have no meaningful Q, so only searched moves get a row.
        size_t shown = 0;
        while (shown < root_moves.size() && shown < static_cast<size_t>(max_rows) && root_moves[shown].visits > 0) {
            ++shown;
        }
        for (size_t i = 0; i < shown; ++i) {
            const auto& m = root_moves[i];
            char numbers[32];
            std::snprintf(numbers, sizeof numbers, "%6.1f%%  %+.2f", m.share * 100.0f, m.q);
            std::string move = moves::to_string(m.move, true);
            move.resize(6, ' ');

            Element line = hbox({
                text(m.move == played ? "► " : "  "),
                text(move),
                text(std::string(numbers).substr(0, 7) + " "),
                gauge(top_share > 0 ? m.share / top_share : 0) | size(WIDTH, EQUAL, 10),
                text(std::string(numbers).substr(7)),
            });
            if (m.move == played) line = line | bold | ftxui::color(PLAYED);
            lines.push_back(line);
        }

        if (root_moves.size() > shown) {
            float rest = 0;
            for (size_t i = shown; i < root_moves.size(); ++i) rest += root_moves[i].share;
            char buf[48];
            std::snprintf(buf, sizeof buf, "  +%zu more: %.1f%%", root_moves.size() - shown, rest * 100.0f);
            lines.push_back(text(buf) | dim);
        }
        return window(text(" " + title + " ") | bold, vbox(std::move(lines)));
    }

    std::array<float, 64> move_heat(const std::vector<search::RootMove>& root_moves) {
        std::array<float, 64> heat{};
        float top_share = 0;
        for (const auto& m : root_moves) top_share = std::max(top_share, m.share);
        if (top_share <= 0) return heat;
        for (const auto& m : root_moves) {
            const int to = moves::get_to(m.move);
            heat[to] = std::max(heat[to], m.share / top_share);
        }
        return heat;
    }

    Element move_text(const std::vector<moves::Move>& history, const int start_fullmove,
                      const COLOR start_color, const int width, const int lines) {
        std::vector<std::string> pairs;
        int number = start_fullmove;
        size_t k = 0;
        if (start_color == BLACK && !history.empty()) {
            pairs.push_back(std::to_string(number) + "... " + moves::to_string(history[0], true));
            ++number;
            k = 1;
        }
        for (; k < history.size(); k += 2) {
            std::string pair = std::to_string(number) + ". " + moves::to_string(history[k], true);
            if (k + 1 < history.size()) pair += " " + moves::to_string(history[k + 1], true);
            pairs.push_back(pair);
            ++number;
        }

        std::vector<std::string> wrapped;
        for (const auto& pair : pairs) {
            if (wrapped.empty() || static_cast<int>(wrapped.back().size() + 2 + pair.size()) > width) {
                wrapped.push_back(pair);
            } else {
                wrapped.back() += "  " + pair;
            }
        }

        Elements out;
        if (wrapped.empty()) out.push_back(text("No moves yet") | dim);
        const size_t first = wrapped.size() > static_cast<size_t>(lines) ? wrapped.size() - lines : 0;
        for (size_t r = first; r < wrapped.size(); ++r) out.push_back(text(wrapped[r]));
        while (static_cast<int>(out.size()) < lines) out.push_back(text(""));
        return vbox(std::move(out));
    }
}
