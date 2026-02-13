#include "engine_init.h"
#include "uci.h"

int main() {
    Engine::init();
    UCIHandler uci;
    uci.loop();
    return 0;
}
