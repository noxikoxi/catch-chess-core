#include <string>
#include <tuple>
#include <vector>
#include <gtest/gtest.h>

#include <ftxui/dom/node.hpp>
#include <ftxui/screen/screen.hpp>

#include "engine_init.h"
#include "view.h"

namespace {
    std::vector<std::string> render_rows(const ftxui::Element& element, const int width, const int height) {
        auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(width), ftxui::Dimension::Fixed(height));
        ftxui::Render(screen, element);
        std::vector<std::string> rows;
        for (int y = 0; y < height; ++y) {
            std::string row;
            for (int x = 0; x < width; ++x) {
                const std::string& c = screen.CellAt(x, y).character;
                row += c.empty() ? " " : c;
            }
            rows.push_back(row);
        }
        return rows;
    }
}

class TuiViewTest : public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        Engine::init();
        board.reset_position();
    }
};

TEST_F(TuiViewTest, StartPositionFromWhite) {
    tui::BoardView view;
    view.board = &board;
    view.ascii = true;
    view.cursor = E2;

    const auto rows = render_rows(tui::board_view(view), 30, 9);
    EXPECT_NE(rows[0].find("8  r  n  b  q  k  b  n  r"), std::string::npos) << rows[0];
    EXPECT_NE(rows[6].find("2  P  P  P  P [P] P  P  P"), std::string::npos) << rows[6];
    EXPECT_NE(rows[7].find("1  R  N  B  Q  K  B  N  R"), std::string::npos) << rows[7];
    EXPECT_NE(rows[8].find("a  b  c  d  e  f  g  h"), std::string::npos) << rows[8];
}

TEST_F(TuiViewTest, FlippedBoardShowsBlackAtTheBottom) {
    tui::BoardView view;
    view.board = &board;
    view.ascii = true;
    view.flipped = true;

    const auto rows = render_rows(tui::board_view(view), 30, 9);
    EXPECT_NE(rows[0].find("1  R  N  B  K  Q  B  N  R"), std::string::npos) << rows[0];
    EXPECT_NE(rows[7].find("8  r  n  b  k  q  b  n  r"), std::string::npos) << rows[7];
    EXPECT_NE(rows[8].find("h  g  f  e  d  c  b  a"), std::string::npos) << rows[8];
}

TEST_F(TuiViewTest, LargerScaleUsesBiggerSquares) {
    EXPECT_EQ(tui::board_width(1), 42);
    EXPECT_EQ(tui::board_height(1), 17);

    tui::BoardView view;
    view.board = &board;
    view.ascii = true;
    view.scale = 1;

    const auto rows = render_rows(tui::board_view(view), 42, 17);
    EXPECT_NE(rows[1].find("8   r    n    b    q    k    b    n    r"), std::string::npos) << rows[1];
    EXPECT_EQ(rows[0].find_first_not_of(' '), std::string::npos) << rows[0];
    EXPECT_NE(rows[16].find("a    b    c    d    e    f    g    h"), std::string::npos) << rows[16];
}

TEST_F(TuiViewTest, LargestScaleCentresOneGlyphPerSquare) {
    tui::BoardView view;
    view.board = &board;
    view.scale = tui::MAX_SCALE;
    view.cursor = A1;

    const auto rows = render_rows(tui::board_view(view), tui::board_width(2), tui::board_height(2));
    EXPECT_EQ(rows[0].find_first_not_of(' '), std::string::npos) << rows[0];
    EXPECT_NE(rows[1].find("8    ♜      ♞      ♝      ♛      ♚"), std::string::npos) << rows[1];
    EXPECT_NE(rows[22].find("1   [♜]"), std::string::npos) << rows[22];
}

TEST_F(TuiViewTest, MoveTextWrapsAndKeepsAFixedHeight) {
    std::vector<moves::Move> history;
    for (const char* s : {"e2e4", "e7e5", "g1f3", "b8c6", "f1b5"}) {
        const moves::Move m = moves::parse_string_to_move(board, s);
        board.make_move(m);
        history.push_back(m);
    }

    const auto rows = render_rows(tui::move_text(history, 1, WHITE, 26, 4), 26, 4);
    EXPECT_NE(rows[0].find("1. e2e4 e7e5  2. g1f3 b8c6"), std::string::npos) << rows[0];
    EXPECT_NE(rows[1].find("3. f1b5"), std::string::npos) << rows[1];
    EXPECT_EQ(rows[3].find_first_not_of(' '), std::string::npos) << rows[3];

    const auto empty = render_rows(tui::move_text({}, 1, WHITE, 26, 4), 26, 4);
    EXPECT_NE(empty[0].find("No moves yet"), std::string::npos) << empty[0];
}

TEST_F(TuiViewTest, CandidatesPanelRanksMovesAndMarksThePlayedOne) {
    std::vector<search::RootMove> root_moves;
    for (const auto& [uci, share, q] : std::vector<std::tuple<const char*, float, float>>{
             {"e2e4", 0.5f, 0.12f}, {"d2d4", 0.3f, 0.08f}, {"g1f3", 0.15f, 0.05f}, {"c2c4", 0.05f, -0.01f}}) {
        Board b = board;
        root_moves.push_back({moves::parse_string_to_move(b, uci), 100, share, q, 0.1f});
    }

    const auto rows = render_rows(tui::candidates_panel("View", root_moves, root_moves[1].move, 3), 40, 7);
    EXPECT_NE(rows[2].find("e2e4    50.0%"), std::string::npos) << rows[2];
    EXPECT_NE(rows[2].find("+0.12"), std::string::npos) << rows[2];
    EXPECT_NE(rows[3].find("► d2d4"), std::string::npos) << rows[3];
    EXPECT_NE(rows[5].find("+1 more: 5.0%"), std::string::npos) << rows[5];

    // Unvisited moves get no row of their own.
    std::vector<search::RootMove> with_unvisited = {root_moves[0], root_moves[1]};
    with_unvisited.push_back({root_moves[3].move, 0, 0.0f, 0.0f, 0.2f});
    const auto short_rows = render_rows(tui::candidates_panel("View", with_unvisited, 0, 10), 40, 6);
    EXPECT_EQ(short_rows[4].find("c2c4"), std::string::npos) << short_rows[4];
    EXPECT_NE(short_rows[4].find("+1 more: 0.0%"), std::string::npos) << short_rows[4];

    const auto heat = tui::move_heat(root_moves);
    EXPECT_FLOAT_EQ(heat[E4], 1.0f);
    EXPECT_FLOAT_EQ(heat[D4], 0.6f);
    EXPECT_FLOAT_EQ(heat[A1], 0.0f);
}

TEST_F(TuiViewTest, LegalTargetsAreMarked) {
    tui::BoardView view;
    view.board = &board;
    view.ascii = true;
    view.selected = E2;
    view.targets = (1ULL << E3) | (1ULL << E4);

    const auto rows = render_rows(tui::board_view(view), 30, 9);
    EXPECT_NE(rows[4].find("•"), std::string::npos) << rows[4];
    EXPECT_NE(rows[5].find("•"), std::string::npos) << rows[5];
}
