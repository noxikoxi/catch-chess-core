#include <algorithm>
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "board.h"

#include "engine_init.h"
#include "moves.h"
#include "types.h"

class BoardTest : public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        Engine::init();
        board.reset_position();
    }

    void perft_dual_hash_check(const int depth) {
        if (depth == 0) return;

        moves::MoveList list;
        generate_legal_moves(board, list);

        for (const auto m : list) {
            const U64 board_hash_before = board.hash();
            const U64 pawn_hash_before = board.pawns_hash();

            board.make_move(m);

            // Incremental vs full gen after move
            const U64 inc_board = board.hash();
            const U64 inc_pawn = board.pawns_hash();

            board.generate_hash();
            board.generate_pawns_hash();

            if (inc_board != board.hash()) throw std::runtime_error("Board Hash mismatch!");
            if (inc_pawn != board.pawns_hash()) throw std::runtime_error("Pawn Hash mismatch!");

            perft_dual_hash_check(depth - 1);

            board.unmake_move(m);

            if (board.hash() != board_hash_before) throw std::runtime_error("Undo Board Hash failed!");
            if (board.pawns_hash() != pawn_hash_before) throw std::runtime_error("Undo Pawn Hash failed!");
        }
    }
};

TEST_F(BoardTest, InitialPosition) {
    Board new_board;
    new_board.reset_position();
    ASSERT_TRUE(board == new_board);
}

TEST_F(BoardTest, MakeUndoQuietMove) {
    const Board board_copy = board;
    const moves::Move move = moves::create_move(E2, E4, moves::QUIET);

    board.make_move(move);
    board.unmake_move(move);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoCapture) {
    board.make_move(moves::create_move(E2, E4, moves::QUIET));
    board.make_move(moves::create_move(D7, D5, moves::QUIET));
    const Board board_copy = board;

    const moves::Move capture = moves::create_move(E4, D5, moves::CAPTURE);
    board.make_move(capture);
    board.unmake_move(capture);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoKingCastle) {
    board.remove_piece(WHITE, KNIGHT, G1);
    board.remove_piece(WHITE, BISHOP, F1);
    const Board board_copy = board;

    const moves::Move castle = moves::create_move(E1, G1, moves::KING_CASTLE);
    board.make_move(castle);
    board.unmake_move(castle);
    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoQueenCastle) {
    board.remove_piece(WHITE, KNIGHT, B1);
    board.remove_piece(WHITE, BISHOP, C1);
    board.remove_piece(WHITE, QUEEN, D1);
    const Board board_copy = board;

    const moves::Move castle = moves::create_move(E1, C1, moves::QUEEN_CASTLE);
    board.make_move(castle);
    board.unmake_move(castle);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoEnPassant) {
    board.make_move(moves::create_move(E2, E4, moves::QUIET));
    board.make_move(moves::create_move(A7, A6, moves::QUIET));
    board.make_move(moves::create_move(E4, E5, moves::QUIET));
    board.make_move(moves::create_move(D7, D5, moves::QUIET));

    const Board board_copy = board;
    const moves::Move en_passant = moves::create_move(E5, D6, moves::EN_PASSANT);
    board.make_move(en_passant);
    board.unmake_move(en_passant);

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
    board.unmake_move(promotion);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, MakeUndoPromotionWithCapture) {
    // Set up a position for promotion
    board.remove_piece(BLACK, PAWN, A7);
    board.add_piece(WHITE, PAWN, A7);
    const Board board_copy = board;

    const moves::Move promotion = moves::create_move(A7, B8, moves::PC_QUEEN);
    board.make_move(promotion);
    board.unmake_move(promotion);

    ASSERT_TRUE(board == board_copy);
}

TEST_F(BoardTest, RemoveCastlingRightsKingMove) {
    // Remove pieces blocking castling (for white king side)
    board.remove_piece(WHITE, KNIGHT, G1);
    board.remove_piece(WHITE, BISHOP, F1);

    // Move the king
    moves::Move king_move = moves::create_move(E1, F1, moves::QUIET);
    board.make_move(king_move);

    ASSERT_EQ(board.get_castling_rights() & 0b0011, 0b0000); // White castling rights should be 0
    ASSERT_EQ(board.get_castling_rights() & 0b1100, 0b1100); // Black castling should be unchanged

    // Remove pieces blocking castling (for black king side)
    board.remove_piece(BLACK, KNIGHT, G8);
    board.remove_piece(BLACK, BISHOP, F8);

    king_move = moves::create_move(E8, F8, moves::QUIET);
    board.make_move(king_move);
    ASSERT_EQ(board.get_castling_rights() & 0b1100, 0b0000); // Black castling rights should be 0
}

TEST_F(BoardTest, RemoveCastlingRightsRookMove) {
    board.remove_piece(WHITE, KNIGHT, G1);
    board.remove_piece(WHITE, BISHOP, F1);
    board.remove_piece(BLACK, KNIGHT, G8);
    board.remove_piece(BLACK, BISHOP, F8);

    // White rook move
    board.make_move(moves::create_move(H1, H3, moves::QUIET));
    ASSERT_EQ(board.get_castling_rights(), 0b1101);
    board.make_move(moves::create_move(A1, A3, moves::QUIET));
    ASSERT_EQ(board.get_castling_rights(), 0b1100);

    // Black rook move
    board.make_move(moves::create_move(H8, H6, moves::QUIET));
    ASSERT_EQ(board.get_castling_rights(), 0b0100);
    board.make_move(moves::create_move(A8, A6, moves::QUIET));
    ASSERT_EQ(board.get_castling_rights(), 0b0000);
}

TEST_F(BoardTest, RemoveCastlingRightsRookCapture) {
    board.remove_piece(WHITE, PAWN, A2);
    board.remove_piece(WHITE, PAWN, H2);
    board.remove_piece(BLACK, PAWN, A7);
    board.remove_piece(BLACK, PAWN, H7);

    const auto board_copy = board;

    // White rook capture
    board.make_move(moves::create_move(H1, H8, moves::CAPTURE));
    ASSERT_EQ(board.get_castling_rights() & 0b1111, 0b0101);
    board.make_move(moves::create_move(A1, A8, moves::CAPTURE));
    ASSERT_EQ(board.get_castling_rights() & 0b1111, 0b0000);

    board = board_copy;

    // Black rook capture
    board.make_move(moves::create_move(H8, H1, moves::CAPTURE));
    ASSERT_EQ(board.get_castling_rights() & 0b1111, 0b0101);
    board.make_move(moves::create_move(A8, A1, moves::CAPTURE));
    ASSERT_EQ(board.get_castling_rights() & 0b1111, 0b0000);
}

TEST_F(BoardTest, IsSquareAttackedPawn) {
    board = {};
    board.add_piece(BLACK, PAWN, D3);
    EXPECT_TRUE(board.is_square_attacked(C2, BLACK));
    EXPECT_TRUE(board.is_square_attacked(E2, BLACK));
    EXPECT_FALSE(board.is_square_attacked(D2, BLACK));
}

TEST_F(BoardTest, IsSquareAttackedMatchesFullAttackMap) {
    const std::vector<std::string> fens = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "8/2p1p3/P2p4/KP5r/1R3p1k/2P4p/4P1P1/8 w - - 0 1",
        "4k3/3P4/8/3pP3/8/8/8/R3K2R w KQ d6 0 1",
    };

    for (const auto& fen : fens) {
        board.load_fen_position(fen);
        for (const COLOR c : {WHITE, BLACK}) {
            const U64 full_map = board.get_attacks_by_color(c);
            for (int sq = 0; sq < 64; ++sq) {
                const bool expected = (full_map & get_bitboard(sq)) != 0;
                EXPECT_EQ(board.is_square_attacked(static_cast<SQUARE>(sq), c), expected)
                    << "Mismatch at sq=" << sq << " color=" << c << " fen=" << fen;
            }
        }
    }
}

TEST_F(BoardTest, WhiteKingsideCastleBlockedWhenG1Attacked) {
    // Black rook on g8 attacks g1 while e1 and f1 are safe.
    board.load_fen_position("4k1r1/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    moves::MoveList list;
    moves::generate_moves(board, list);

    const moves::Move white_oo = moves::create_move(E1, G1, moves::KING_CASTLE);
    const moves::Move white_ooo = moves::create_move(E1, C1, moves::QUEEN_CASTLE);
    EXPECT_EQ(std::find(list.begin(), list.end(), white_oo), list.end());
    EXPECT_NE(std::find(list.begin(), list.end(), white_ooo), list.end());
}

// --- HASH TESTS ---

TEST_F(BoardTest, PawnHash_PawnMoveUpdatesHash) {
    const U64 initial_pawn_hash = board.pawns_hash();

    board.make_move(moves::create_move(E2, E4, moves::QUIET));
    ASSERT_NE(board.pawns_hash(), initial_pawn_hash);

    const U64 incremental_hash = board.pawns_hash();
    board.generate_pawns_hash();
    ASSERT_EQ(board.pawns_hash(), incremental_hash);
}

TEST_F(BoardTest, PawnHash_PieceMoveDoesNotChangeHash) {
    const U64 initial_pawn_hash = board.pawns_hash();

    // Knight g1-f3
    board.make_move(moves::create_move(G1, F3, moves::QUIET));

    ASSERT_EQ(board.pawns_hash(), initial_pawn_hash);

    board.generate_pawns_hash();
    ASSERT_EQ(board.pawns_hash(), initial_pawn_hash);
}

TEST_F(BoardTest, PawnHash_CaptureOfPawn) {
    board.clear_position();
    board.add_piece(WHITE, ROOK, A1);
    board.add_piece(BLACK, PAWN, A2);
    board.add_piece(WHITE, KING, E1);
    board.add_piece(BLACK, KING, E8);
    board.generate_pawns_hash();

    const U64 start_hash = board.pawns_hash();

    // Rook captures pawn
    board.make_move(moves::create_move(A1, A2, moves::CAPTURE));

    // Hash should change as pawn is captured
    ASSERT_NE(board.pawns_hash(), start_hash);

    const U64 current = board.pawns_hash();
    board.generate_pawns_hash();
    ASSERT_EQ(current, board.pawns_hash());
}

TEST_F(BoardTest, PawnHash_CaptureOfPiece) {
    board.clear_position();
    board.add_piece(WHITE, ROOK, A1);
    board.add_piece(BLACK, KNIGHT, A2);
    board.add_piece(WHITE, KING, E1);
    board.add_piece(BLACK, KING, E8);
    board.add_piece(WHITE, PAWN, H2);
    board.generate_pawns_hash();

    const U64 start_hash = board.pawns_hash();

    // Rook captures Knight
    board.make_move(moves::create_move(A1, A2, moves::CAPTURE));

    // Pawn Hash should not change
    ASSERT_EQ(board.pawns_hash(), start_hash);
}

TEST_F(BoardTest, PawnHash_EnPassant) {
    board.load_fen_position("rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3");

    const U64 pre_move_hash = board.pawns_hash();

    // e5xf6 e.p.
    board.make_move(moves::create_move(E5, F6, moves::EN_PASSANT));

    ASSERT_NE(board.pawns_hash(), pre_move_hash);

    const U64 incremental = board.pawns_hash();
    board.generate_pawns_hash();
    ASSERT_EQ(incremental, board.pawns_hash());
}

TEST_F(BoardTest, ZobristSameHashAfterNMoves) {
    const std::vector test_moves = {
        moves::create_move(E2, E4, moves::QUIET),
        moves::create_move(E7, E5, moves::QUIET),
        moves::create_move(G1, F3, moves::QUIET),
    };

    for (const auto& m : test_moves) {
        board.make_move(m);
    }

    const auto h = board.hash();
    board.generate_hash();
    ASSERT_EQ(h, board.hash());
}

TEST_F(BoardTest, ZobristSameHashAfterNMovesWithUnmake) {
    const std::vector test_moves = {
        moves::create_move(E2, E4, moves::QUIET),
        moves::create_move(E7, E5, moves::QUIET),
        moves::create_move(G1, F3, moves::QUIET),
    };

    for (const auto& m : test_moves) {
        board.make_move(m);
    }
    board.unmake_move(test_moves[2]);

    const auto h = board.hash();
    board.generate_hash();
    ASSERT_EQ(h, board.hash());

    board.unmake_move(test_moves[1]);

    const auto h1 = board.hash();
    board.generate_hash();
    ASSERT_EQ(h1, board.hash());
}

TEST_F(BoardTest, ZobristIncrementalUpdate) {
    const std::vector test_moves = {
        moves::create_move(E2, E4, moves::QUIET),
        moves::create_move(E7, E5, moves::QUIET),
        moves::create_move(G1, F3, moves::QUIET),
        moves::create_move(B8, C6, moves::QUIET),
        moves::create_move(F1, B5, moves::QUIET),
        moves::create_move(A7, A5, moves::QUIET),
    };

    for (const auto& m : test_moves) {
        board.make_move(m);
        const auto prev_hash = board.hash();
        board.generate_hash();

        ASSERT_EQ(prev_hash, board.hash());
    }
}

// Check if different combinations with same effect gives the same hash
TEST_F(BoardTest, ZobristTransposition) {
    Board b2;

    board.make_move(moves::create_move(E2, E4, moves::QUIET));
    board.make_move(moves::create_move(E7, E5, moves::QUIET));
    board.make_move(moves::create_move(G1, F3, moves::QUIET));
    board.make_move(moves::create_move(B8, A6, moves::QUIET));
    board.make_move(moves::create_move(F1, B5, moves::QUIET));

    b2.reset_position();
    b2.make_move(moves::create_move(G1, F3, moves::QUIET));
    b2.make_move(moves::create_move(B8, A6, moves::QUIET));
    b2.make_move(moves::create_move(E2, E4, moves::QUIET));
    b2.make_move(moves::create_move(E7, E5, moves::QUIET));
    b2.make_move(moves::create_move(F1, B5, moves::QUIET));

    ASSERT_EQ(board.pawns_hash(), b2.pawns_hash());
    ASSERT_EQ(board.hash(), b2.hash());
}

TEST_F(BoardTest, PawnHash_Promotion) {
    board.clear_position();
    board.add_piece(WHITE, PAWN, A7);
    board.add_piece(WHITE, KING, E1);
    board.add_piece(BLACK, KING, E8);
    board.generate_pawns_hash();

    const U64 start_hash = board.pawns_hash();

    // Promotion Queen
    board.make_move(moves::create_move(A7, A8, moves::PROMOTION_QUEEN));

    ASSERT_NE(board.pawns_hash(), start_hash);

    // No pawns after promotion => hash = 0
    const U64 after_hash = board.pawns_hash();
    board.generate_pawns_hash();
    ASSERT_EQ(after_hash, board.pawns_hash());
    ASSERT_EQ(after_hash, 0);
}

TEST_F(BoardTest, PerftCheckAllHashes) {
    EXPECT_NO_THROW({
        perft_dual_hash_check(4);
    });
}

TEST_F(BoardTest, PerftCheckAllHashesSpecificPosition) {
    board.load_fen_position("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");

    EXPECT_NO_THROW({
        perft_dual_hash_check(3);
    });
}