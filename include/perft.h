#ifndef CHESS_CORE_PERFT_H
#define CHESS_CORE_PERFT_H

#include "board.h"
#include "types.h"
#include <string>

class Perft {
    Board board;

public:
    explicit Perft(const Board& b) : board(b) {}
    Perft() : board(Board()) {}

    void reset_board();
    void set_board(std::string fen);
    
    U64 perft(int depth);
    std::pair<U64, double> perft_with_time(int depth);
};
#endif //CHESS_CORE_PERFT_H