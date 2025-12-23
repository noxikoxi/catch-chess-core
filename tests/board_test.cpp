#include <gtest/gtest.h>
#include <vector>
#include "board.h"

#include "bitboard.h"
#include "moves.h"
#include "types.h"

class BoardTest : public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        board.reset_position();
        precompute_attack_tables();
    }
};

TEST_F(BoardTest, InitialPosition) {
    Board new_board;
    new_board.reset_position();
    ASSERT_TRUE(board == new_board);
}

TEST_F(BoardTest, MakeUndoQuietMove) {
    const Board board_copy = board;
    const moves::Move move = moves::create_move(E2, E4, moves::DOUBLE_PUSH);

    board.make_move(move);
    board.undo_move(move);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoCapture) {
    board.make_move(moves::create_move(E2, E4, moves::DOUBLE_PUSH));
    board.make_move(moves::create_move(D7, D5, moves::DOUBLE_PUSH));
    const Board board_copy = board;

    const moves::Move capture = moves::create_move(E4, D5, moves::CAPTURE);
    board.make_move(capture);
    board.undo_move(capture);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoKingCastle) {
    board.remove_piece(WHITE, KNIGHT, G1);
    board.remove_piece(WHITE, BISHOP, F1);
    const Board board_copy = board;

    const moves::Move castle = moves::create_move(E1, G1, moves::KING_CASTLE);
    board.make_move(castle);
    board.undo_move(castle);
    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoQueenCastle) {
    board.remove_piece(WHITE, KNIGHT, B1);
    board.remove_piece(WHITE, BISHOP, C1);
    board.remove_piece(WHITE, QUEEN, D1);
    const Board board_copy = board;

    const moves::Move castle = moves::create_move(E1, C1, moves::QUEEN_CASTLE);
    board.make_move(castle);
    board.undo_move(castle);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoEnPassant) {
    board.make_move(moves::create_move(E2, E4, moves::DOUBLE_PUSH));
    board.make_move(moves::create_move(A7, A6, moves::QUIET));
    board.make_move(moves::create_move(E4, E5, moves::QUIET));
    board.make_move(moves::create_move(D7, D5, moves::DOUBLE_PUSH));

    const Board board_copy = board;
    const moves::Move en_passant = moves::create_move(E5, D6, moves::EN_PASSANT);
    board.make_move(en_passant);
    board.undo_move(en_passant);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoPromotion) {
    // Set up a position for promotion
    board.remove_piece(BLACK, PAWN, B7);
    board.add_piece(WHITE, PAWN, B7);
    board.remove_piece(BLACK, KNIGHT, B8);
    const Board board_copy = board;

    const moves::Move promotion = moves::create_move(B7, B8, moves::PROMOTION_QUEEN);
    board.make_move(promotion);
    board.undo_move(promotion);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoPromotionWithCapture) {
    // Set up a position for promotion
    board.remove_piece(BLACK, PAWN, A7);
    board.add_piece(WHITE, PAWN, A7);
    const Board board_copy = board;

    const moves::Move promotion = moves::create_move(A7, B8, moves::PC_QUEEN);
    board.make_move(promotion);
    board.undo_move(promotion);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, RemoveCastlingRightsKingMove) {
    // Remove pieces blocking castling (for white king side)
    board.remove_piece(WHITE, KNIGHT, G1);
    board.remove_piece(WHITE, BISHOP, F1);

    // Move the king
    moves::Move king_move = moves::create_move(E1, F1, moves::QUIET);
    board.make_move(king_move);

    ASSERT_EQ(board.possible_castling & 0b0011, 0b0000); // White castling rights should be 0
    ASSERT_EQ(board.possible_castling & 0b1100, 0b1100); // Black castling should be unchanged

    // Remove pieces blocking castling (for black king side)
    board.remove_piece(BLACK, KNIGHT, G8);
    board.remove_piece(BLACK, BISHOP, F8);

    king_move = moves::create_move(E8, F8, moves::QUIET);
    board.make_move(king_move);
    ASSERT_EQ(board.possible_castling & 0b1100, 0b0000); // Black castling rights should be 0
}

TEST_F(BoardTest, RemoveCastlingRightsRookMove) {
    board.remove_piece(WHITE, KNIGHT, G1);
    board.remove_piece(WHITE, BISHOP, F1);
    board.remove_piece(BLACK, KNIGHT, G8);
    board.remove_piece(BLACK, BISHOP, F8);

    // White rook move
    board.make_move(moves::create_move(H1, H3, moves::QUIET));
    ASSERT_EQ(board.possible_castling, 0b1101);
    board.make_move(moves::create_move(A1, A3, moves::QUIET));
    ASSERT_EQ(board.possible_castling, 0b1100);

    // Black rook move
    board.make_move(moves::create_move(H8, H6, moves::QUIET));
    ASSERT_EQ(board.possible_castling, 0b1000);
    board.make_move(moves::create_move(A8, A6, moves::QUIET));
    ASSERT_EQ(board.possible_castling, 0b0000);
}

TEST_F(BoardTest, RemoveCastlingRightsRookCapture) {
    board.remove_piece(WHITE, PAWN, A2);
    board.remove_piece(WHITE, PAWN, H2);
    board.remove_piece(BLACK, PAWN, A7);
    board.remove_piece(BLACK, PAWN, H7);

    const auto board_copy = board;

    // White rook capture
    board.make_move(moves::create_move(H1, H8, moves::CAPTURE));
    ASSERT_EQ(board.possible_castling & 0b1111, 0b0101);
    board.make_move(moves::create_move(A1, A8, moves::CAPTURE));
    ASSERT_EQ(board.possible_castling & 0b1111, 0b0000);

    board = board_copy;

    // Black rook capture
    board.make_move(moves::create_move(H8, H1, moves::CAPTURE));
    ASSERT_EQ(board.possible_castling & 0b1111, 0b0101);
    board.make_move(moves::create_move(A8, A1, moves::CAPTURE));
    ASSERT_EQ(board.possible_castling & 0b1111, 0b0000);
}

TEST_F(BoardTest, IsSquareAttackedPawn) {
    board = {};
    board.add_piece(BLACK, PAWN, D3);
    EXPECT_TRUE(board.is_square_attacked(C2, BLACK));
    EXPECT_TRUE(board.is_square_attacked(E2, BLACK));
    EXPECT_FALSE(board.is_square_attacked(D2, BLACK));
}