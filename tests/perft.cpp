#include <iostream>
#include <gtest/gtest.h>
#include <chrono>
#include "board.h"
#include "moves.h"
#include "bitboard.h"

U64 perft(Board& board, const int depth) {
    if (depth == 0) return 1ULL;

    U64 nodes = 0;
    moves::MoveList list;
    moves::generate_moves(board, list);
    const auto enemy_color = static_cast<COLOR>(board.color_to_move ^ 1);
    const auto color = board.color_to_move;

    for (int i = 0; i < list.size(); i++) {
        board.make_move(list.moves[i]);
        if (!board.is_square_attacked(board.king_sq[color], enemy_color)) {
            nodes += perft(board, depth - 1);
        }
        board.undo_move(list.moves[i]);
    }
    return nodes;
}

TEST(PerftTest, StartPosition) {
    Board board;
    board.reset_position();
    precompute_attack_tables();

    struct TestCase {
        int depth;
        U64 expected_nodes;
    };

    std::vector<TestCase> tests = {
        {1, 20ULL},
        {2, 400ULL},
        {3, 8902ULL},
        {4, 197281ULL},
        {5, 4865609ULL},
{6, 119060324ULL},
        {7, 3195901860ULL}
    };

    for (const auto&[depth, expected_nodes] : tests) {
        auto start = std::chrono::high_resolution_clock::now();

        U64 result = perft(board, depth);

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = end - start;

        std::cout << "[ PERFT ] Depth: " << depth
                  << " | Nodes: " << result
                  << " | Time: " << std::fixed << std::setprecision(5) << elapsed.count() << "s";

        if (elapsed.count() > 0) {
            std::cout << " | NPS: " << static_cast<U64>(result / elapsed.count());
        }
        std::cout << std::endl;

        EXPECT_EQ(result, expected_nodes) << "Failed at depth " << depth;
    }
}
