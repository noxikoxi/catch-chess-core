#include <chrono>
#include "perft.h"

void Perft::reset_board()
{
    board.reset_position();
}

void Perft::set_board(std::string fen)
{
    board.load_fen_position(fen);
}

U64 Perft::perft(const int depth)
{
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

std::pair<U64, double> Perft::perft_with_time(const int depth)
{
    const auto start = std::chrono::steady_clock::now();

    U64 total_nodes = perft(depth);

    const auto end = std::chrono::steady_clock::now();

    std::chrono::duration<double> elapsed_seconds = end - start;

    return {total_nodes, elapsed_seconds.count()};
}
