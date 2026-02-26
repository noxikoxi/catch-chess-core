#include "engine_init.h"
#include "evaluation.h"
#include "uci.h"

int main() {
    Engine::init();
    precompute_evaluation_masks();
    UCIHandler uci;
    uci.loop();
    return 0;
}
