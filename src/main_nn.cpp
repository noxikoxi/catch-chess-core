#include <iostream>

#include "config.h"
#include "engine_init.h"
#include "mcts.h"
#include "nn.h"
#include "uci.h"

int main() {
    torch::jit::setGraphExecutorOptimize(false);
    Engine::init();
    config::name = "ChessEngine mcts";


    auto& net = nn::ChessNet::get_instance();
    net.load_model("/home/cacht/chess_engines/chessdata/weights1/model_it50000.pt");

    if (!net.is_loaded()) {
        std::cerr << "ERROR: load model failed" << std::endl;
        return 1;
    }

    auto nn_reset = [] {
        std::cout << "info string NN Engine Reset" << std::endl;
    };

    UCIHandler uci(mcts::find_best_move, nn_reset);
    uci.loop();

    return 0;
}
