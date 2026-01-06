#ifndef UCI_H
#define UCI_H
#include "board.h"

class UCIHandler {
    Board board;
    void handle_position(std::istringstream& is);
    void handle_go(std::istringstream& is);

public:
    void loop();
    UCIHandler();
};


#endif // UCI_H