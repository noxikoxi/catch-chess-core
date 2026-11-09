#include <gtest/gtest.h>

#include "engine_init.h"
#include "game.h"

using tui::Game;
using tui::GameResult;

class GameTest : public ::testing::Test {
protected:
    Game game;

    void SetUp() override {
        Engine::init();
        game.reset();
    }

    void play(const std::initializer_list<const char*> uci_moves) {
        for (const char* s : uci_moves) {
            Board b = game.board();
            const moves::Move m = moves::parse_string_to_move(b, s);
            ASSERT_NE(m, 0) << "illegal move " << s;
            game.play(m);
        }
    }
};

TEST_F(GameTest, StartPositionIsOngoingWithTwentyMoves) {
    EXPECT_EQ(game.legal_moves().size(), 20);
    EXPECT_EQ(game.result(), GameResult::Ongoing);
    EXPECT_EQ(game.side_to_move(), WHITE);
}

TEST_F(GameTest, FoolsMateIsCheckmateForBlack) {
    play({"f2f3", "e7e5", "g2g4", "d8h4"});
    EXPECT_EQ(game.result(), GameResult::BlackWinsByMate);
}

TEST_F(GameTest, Stalemate) {
    game.load_fen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    EXPECT_EQ(game.result(), GameResult::DrawByStalemate);
}

TEST_F(GameTest, ThreefoldRepetitionOnThirdOccurrence) {
    play({"g1f3", "g8f6", "f3g1", "f6g8"});
    EXPECT_EQ(game.result(), GameResult::Ongoing);
    play({"g1f3", "g8f6", "f3g1", "f6g8"});
    EXPECT_EQ(game.result(), GameResult::DrawByRepetition);
}

TEST_F(GameTest, InsufficientMaterial) {
    game.load_fen("8/8/8/4k3/8/8/8/4K3 w - - 0 1");
    EXPECT_EQ(game.result(), GameResult::DrawByInsufficientMaterial);

    game.load_fen("8/8/8/4k3/8/8/8/2B1K3 w - - 0 1");
    EXPECT_EQ(game.result(), GameResult::DrawByInsufficientMaterial);

    game.load_fen("5b2/8/8/4k3/8/8/8/2B1K3 w - - 0 1");
    EXPECT_EQ(game.result(), GameResult::DrawByInsufficientMaterial);
}

TEST_F(GameTest, MatingMaterialIsNotADraw) {
    game.load_fen("2b5/8/8/4k3/8/8/8/2B1K3 w - - 0 1");
    EXPECT_EQ(game.result(), GameResult::Ongoing);

    game.load_fen("2n5/8/8/4k3/8/8/8/2N1K3 w - - 0 1");
    EXPECT_EQ(game.result(), GameResult::Ongoing);

    game.load_fen("8/8/8/4k3/8/8/4P3/4K3 w - - 0 1");
    EXPECT_EQ(game.result(), GameResult::Ongoing);
}

TEST_F(GameTest, FindMoveHandlesSpecialMoves) {
    EXPECT_NE(game.find_move(E2, E4), 0);
    EXPECT_EQ(game.find_move(E2, E5), 0);

    game.load_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    EXPECT_EQ(moves::get_flag(game.find_move(E1, G1)), moves::KING_CASTLE);
    EXPECT_EQ(moves::get_flag(game.find_move(E1, C1)), moves::QUEEN_CASTLE);

    game.load_fen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    EXPECT_EQ(moves::get_flag(game.find_move(E5, D6)), moves::EN_PASSANT);

    game.load_fen("8/P6k/8/8/8/8/8/K7 w - - 0 1");
    EXPECT_TRUE(game.is_promotion(A7, A8));
    EXPECT_FALSE(game.is_promotion(A1, A2));
    EXPECT_EQ(moves::get_flag(game.find_move(A7, A8)), moves::PROMOTION_QUEEN);
    EXPECT_EQ(moves::get_flag(game.find_move(A7, A8, KNIGHT)), moves::PROMOTION_KNIGHT);
}

TEST_F(GameTest, UndoRestoresThePosition) {
    EXPECT_FALSE(game.undo());
    const U64 start_hash = game.board().hash();

    play({"e2e4", "e7e5"});
    EXPECT_EQ(game.history().size(), 2u);
    EXPECT_EQ(game.side_to_move(), WHITE);

    EXPECT_TRUE(game.undo());
    EXPECT_TRUE(game.undo());
    EXPECT_TRUE(game.history().empty());
    EXPECT_EQ(game.board().hash(), start_hash);
}

TEST_F(GameTest, ValidatesFen) {
    EXPECT_TRUE(Game::is_valid_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    EXPECT_TRUE(Game::is_valid_fen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1"));
    EXPECT_TRUE(Game::is_valid_fen("4k3/8/8/8/8/8/8/4K3 b"));

    EXPECT_FALSE(Game::is_valid_fen(""));
    EXPECT_FALSE(Game::is_valid_fen("hello world"));
    EXPECT_FALSE(Game::is_valid_fen("8/8/8/8/8/8/8/4K3 w - - 0 1"));
    EXPECT_FALSE(Game::is_valid_fen("4k3/8/8/8/8/8/8/3KK3 w - - 0 1"));
    EXPECT_FALSE(Game::is_valid_fen("4k3/8/8/8/8/8/8/4K4 w - - 0 1"));
    EXPECT_FALSE(Game::is_valid_fen("4k3/8/8/8/8/8/4K3 w - - 0 1"));
    EXPECT_FALSE(Game::is_valid_fen("4k3/8/8/8/8/8/8/4K3 x - - 0 1"));
    EXPECT_FALSE(Game::is_valid_fen("4k3/8/8/8/8/8/8/4K3 w KX - 0 1"));
    EXPECT_FALSE(Game::is_valid_fen("4k3/8/8/8/8/8/8/4K3 w - e4 0 1"));
    // Black, not to move, is in check.
    EXPECT_FALSE(Game::is_valid_fen("4k2R/8/8/8/8/8/8/4K3 w - - 0 1"));
}

TEST_F(GameTest, BoardAtShowsEarlierPositionsWithoutChangingTheGame) {
    const U64 start_hash = game.board().hash();
    play({"e2e4"});
    const U64 after_e4 = game.board().hash();
    play({"e7e5", "g1f3"});
    const U64 current = game.board().hash();

    EXPECT_EQ(game.board_at(0).hash(), start_hash);
    EXPECT_EQ(game.board_at(1).hash(), after_e4);
    EXPECT_EQ(game.board_at(3).hash(), current);
    EXPECT_EQ(game.board_at(1).get_piece_board()[E4], PAWN);
    EXPECT_EQ(game.board_at(1).get_piece_board()[F3], NO_PIECE);

    EXPECT_EQ(game.history().size(), 3u);
    EXPECT_EQ(game.board().hash(), current);
}

TEST_F(GameTest, FenSetsStartingMoveNumberAndColour) {
    game.load_fen("rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 12");
    EXPECT_EQ(game.start_fullmove(), 12);
    EXPECT_EQ(game.start_color(), BLACK);
    EXPECT_TRUE(game.history().empty());
}
