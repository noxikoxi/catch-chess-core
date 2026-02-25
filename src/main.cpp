#include <iostream>
#include "engine_init.h"
#include "uci.h"
#include "nn.h"

int main() {
    torch::jit::setGraphExecutorOptimize(false);
    Engine::init();
    // UCIHandler uci;
    // uci.loop();

    Board board;
    board.reset_position();

    nn::ChessNet net;
    net.load_model("/home/cacht/chess_engines/chessdata/weights1/model_it50000.pt");

    std::cout << net.raw_predict(board) << std::endl;
    std::cout << net.predict(board) << std::endl;
    board.make_move(moves::create_move(E2, E4, moves::QUIET));
    std::cout << net.raw_predict(board) << std::endl;

    return 0;
}
