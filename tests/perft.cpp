#include <iostream>
#include <gtest/gtest.h>
#include <chrono>
#include "board.h"
#include "moves.h"
#include "bitboard.h"
#include "engine_init.h"

struct TestCase {
    int depth;
    U64 expected_nodes;
};

class PerftTest: public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        Engine::init();
        board.reset_position();
    }

    U64 perft(const int depth) {
        if (depth == 0) return 1ULL;

        U64 nodes = 0;
        moves::MoveList list;
        moves::generate_moves(board, list);
        const auto enemy_color = static_cast<COLOR>(board.color_to_move ^ 1);
        const auto color = board.color_to_move;

        for (int i = 0; i < list.size(); i++) {
            board.make_move(list.moves[i]);
            if (!board.is_square_attacked(board.king_sq[color], enemy_color)) {
                nodes += perft(depth - 1);
            }
            board.unmake_move(list.moves[i]);
        }
        return nodes;
    }

    void run_perft_test(std::vector<TestCase>tests) {
        for (const auto&[depth, expected_nodes] : tests) {
            auto start = std::chrono::high_resolution_clock::now();

            U64 result = perft(depth);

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
};

TEST_F(PerftTest, StartPosition) {
    const std::vector<TestCase> tests = {
        {1, 20ULL},
        {2, 400ULL},
        {3, 8902ULL},
        {4, 197281ULL},
        {5, 4865609ULL},
        {6, 119060324ULL},
        {7, 3195901860ULL}
    };
    run_perft_test(tests);
}

TEST_F(PerftTest, Kiwipete) {
    board.load_fen_position("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -");

    const std::vector<TestCase> tests = {
        {1, 48ULL},
        {2, 2039ULL},
        {3, 97862ULL},
        {4, 4085603ULL},
        {5, 193690690ULL},
        {6, 8031647685ULL},
    };

    run_perft_test(tests);
}

TEST_F(PerftTest, Position3) {
    board.load_fen_position("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
    precompute_attack_tables();

    const std::vector<TestCase> tests = {
        {1, 14ULL},
        {2, 191ULL},
        {3, 2812ULL},
        {4, 43238ULL},
        {5, 674624ULL},
        {6, 11030083ULL},
        {7, 178633661ULL},
        {8, 3009794393ULL},
    };

    run_perft_test(tests);
}

TEST_F(PerftTest, Position4) {
    board.load_fen_position("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1");
    precompute_attack_tables();

    const std::vector<TestCase> tests = {
        {1, 6ULL},
        {2, 264ULL},
        {3, 9467ULL},
        {4, 422333ULL},
        {5, 15833292ULL},
        {6, 706045033ULL},
    };

    run_perft_test(tests);
}

TEST_F(PerftTest, Position5) {
    board.load_fen_position("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8");
    precompute_attack_tables();

    const std::vector<TestCase> tests = {
        {1, 44ULL},
        {2, 1486ULL},
        {3, 62379LL},
        {4, 2103487ULL},
        {5, 89941194ULL},
    };

    run_perft_test(tests);
}

TEST_F(PerftTest, Position6) {
    board.load_fen_position("r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10");
    precompute_attack_tables();

    const std::vector<TestCase> tests = {
        {1, 46ULL},
        {2, 2079ULL},
        {3, 89890ULL},
        {4, 3894594ULL},
        {5, 164075551ULL},
        {6, 6923051137ULL}
    };

    run_perft_test(tests);
}

TEST_F(PerftTest, PromoteToCheck) {
    board.load_fen_position("4k3/1P6/8/8/8/8/K7/8 w - - 0 1");
    precompute_attack_tables();

    const std::vector<TestCase> tests = {
        {6, 217342ULL}
    };

    run_perft_test(tests);
}

TEST_F(PerftTest, Stalemate) {
    board.load_fen_position("K1k5/8/P7/8/8/8/8/8 w - - 0 1");
    precompute_attack_tables();

    const std::vector<TestCase> tests = {
        {6, 2217ULL}
    };

    run_perft_test( tests);
}