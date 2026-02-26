#ifndef UCI_H
#define UCI_H
#include <functional>
#include "board.h"

using SearchCallback = std::function<moves::Move(Board&, int, int)>;
using NewGameCallback = std::function<void()>;

class UCIHandler {
    SearchCallback search_func;
    NewGameCallback new_game_func;
    Board board;
    void handle_position(std::istringstream& is);
    void handle_go(std::istringstream& is);

public:
    void loop();
    UCIHandler(const SearchCallback &s_func, const NewGameCallback &new_game_func);
};


#endif // UCI_H