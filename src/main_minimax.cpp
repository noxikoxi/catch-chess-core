#include "engine_init.h"
#include "evaluation.h"
#include "negamax.h"
#include "uci.h"

int main() {
    Engine::init();
    precompute_evaluation_masks();
    auto minimax_reset = [] {
        tt::table.clear();
        negamax::clear_history();
        clear_pawn_cache();
    };
    UCIHandler uci(negamax::find_best_move,minimax_reset);
    uci.loop();
    return 0;
}
