#ifndef UCI_H
#define UCI_H
#include <functional>
#include "board.h"

using SearchCallback = std::function<moves::Move(Board&, int, int, moves::Move)>;
using NewGameCallback = std::function<void()>;
using UciHashOptionCallback = std::function<void(int value)>;

class UCIHandler {
    SearchCallback search_func;
    NewGameCallback new_game_func;
    UciHashOptionCallback hash_option_func;

    Board board;
    void handle_position(std::istringstream& is);
    void handle_go(std::istringstream& is);

    moves::Move last_move;

public:
    void loop();
    UCIHandler(
        const SearchCallback &s_func,
        const NewGameCallback &new_game_func,
        const UciHashOptionCallback &hash_option_func
        );
};


#endif // UCI_H