#ifndef CHESS_CORE_UCI_H
#define CHESS_CORE_UCI_H

#include <functional>
#include <string>
#include <thread>
#include "board.h"

using SearchCallback = std::function<moves::Move(Board&, int, int, moves::Move)>;
using NewGameCallback = std::function<void()>;
using UciHashOptionCallback = std::function<void(int value)>;
using UciThreadsOptionCallback = std::function<void(int value)>;
// Called on "ponderhit" before pondering is cleared, so the engine can restart its clock.
using UciPonderHitCallback = std::function<void()>;

// Milliseconds to think with my_time left on the clock; movestogo 0 means "rest of the game".
int time_budget(int my_time, int my_inc, int movestogo, int move_overhead);

class UCIHandler {
    const char* engine_name;
    const char* engine_author;
    SearchCallback search_func;
    NewGameCallback new_game_func;
    UciHashOptionCallback hash_option_func;
    UciThreadsOptionCallback threads_option_func;
    UciPonderHitCallback ponder_hit_func;
    bool verbose;
    // Whether the engine honors "go depth N" (else the depth token is dropped).
    bool supports_depth;
    // Whether the engine reports MultiPV (else the "MultiPV" option is not advertised).
    bool supports_multipv;
    // Whether the engine supports the Threads option (else it is not advertised).
    bool supports_threads;
    // Whether the engine keeps searching while pondering (else "Ponder" is not advertised).
    bool supports_ponder;
    // Milliseconds of GUI/network lag kept off the clock (UCI "Move Overhead").
    int move_overhead;

    Board board;
    void handle_position(std::istringstream& is);
    void handle_go(std::istringstream& is);

    moves::Move last_move;

    // Background search thread. handle_go() launches the search here so the
    // main loop stays free to read stdin (e.g. "stop") while searching.
    std::thread search_thread;
    // Signal the running search to stop and join its thread (idempotent).
    void stop_and_join();
    // Leave ponder mode and wake a finished search waiting to print bestmove.
    static void end_pondering();

public:
    void loop();
    UCIHandler(
        const char* engine_name,
        const char* engine_author,
        const SearchCallback &s_func,
        const NewGameCallback &new_game_func,
        const UciHashOptionCallback &hash_option_func,
        bool supports_depth = false,
        bool supports_multipv = false,
        const UciThreadsOptionCallback &threads_option_func = {},
        bool supports_threads = false,
        const UciPonderHitCallback &ponder_hit_func = {},
        bool supports_ponder = false
        );
    ~UCIHandler();
};


#endif // CHESS_CORE_UCI_H