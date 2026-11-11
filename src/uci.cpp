#include <algorithm>
#include <iostream>
#include <sstream>
#include <limits>
#include "uci.h"

#include "bench.h"
#include "search_common.h"

// Depth cap used for "go infinite" when no explicit depth is given. Kept below
// negamax's MAX_PLY (128) since it indexes killer_moves[ply]; the search only
// ends on an explicit "stop". MCTS ignores this and relies on stop_search.
static constexpr int UCI_INFINITE_DEPTH = 100;

static constexpr int DEFAULT_MOVE_OVERHEAD = 50;
static constexpr int MIN_TIME_BUDGET = 10;

int time_budget(const int my_time, const int my_inc, const int movestogo, const int move_overhead) {
    const int budget = movestogo > 0 ? my_time / (movestogo + 1)
                                     : my_time / 40 + static_cast<int>(my_inc * 0.7);
    // The increment is only added after the move, so never plan past half of what is left
    return std::max(std::min(budget, my_time / 2) - move_overhead, MIN_TIME_BUDGET);
}

void UCIHandler::end_pondering() {
    search::pondering = false;
    search::pondering.notify_all();
}

void UCIHandler::stop_and_join() {
    search::stop_search = true;
    // A finished ponder search blocks until pondering ends; release it or join hangs.
    end_pondering();
    if (search_thread.joinable()) search_thread.join();
}

UCIHandler::~UCIHandler() {
    stop_and_join();
}

UCIHandler::UCIHandler(
    const char* name,
    const char* author,
    const SearchCallback& s_func,
    const NewGameCallback& new_game_func,
    const UciHashOptionCallback& hash_option_func,
    const bool supports_depth,
    const bool supports_multipv,
    const UciThreadsOptionCallback& threads_option_func,
    const bool supports_threads,
    const UciPonderHitCallback& ponder_hit_func,
    const bool supports_ponder
    ) : engine_name(name), engine_author(author), search_func(s_func), new_game_func(new_game_func), hash_option_func(hash_option_func), threads_option_func(threads_option_func), ponder_hit_func(ponder_hit_func), supports_depth(supports_depth), supports_multipv(supports_multipv), supports_threads(supports_threads), supports_ponder(supports_ponder), move_overhead(DEFAULT_MOVE_OVERHEAD), last_move(0) {
    verbose = true;
    board.reset_position();
}

void UCIHandler::handle_go(std::istringstream& is) {
    // Reap any prior search (a well-behaved GUI sends "stop" first, but be safe).
    stop_and_join();

    std::string token;
    int wtime = 0, btime = 0, winc = 0, binc = 0, movestogo = 40;
    bool has_movestogo = false;
    bool has_clock = false;
    int depth_limit = 0;
    int movetime = 0;
    bool has_movetime = false;
    bool infinite = false;
    bool ponder = false;

    while (is >> token) {
        if (token == "wtime") { is >> wtime; has_clock = true; }
        else if (token == "btime") { is >> btime; has_clock = true; }
        else if (token == "winc") is >> winc;
        else if (token == "binc") is >> binc;
        else if (token == "movestogo") {
            is >> movestogo;
            has_movestogo = true;
        }
        else if (token == "movetime") {
            is >> movetime;
            has_movetime = true;
        }
        else if (token == "depth") {
            is >> depth_limit;
        }
        else if (token == "infinite") {
            infinite = true;
        }
        else if (token == "ponder") {
            ponder = true;
        }
    }

    if (!supports_depth) depth_limit = 0;  // drop depth for engines that ignore it

    int time_limit;
    if (infinite) {
        // No time/depth cap: search runs until an explicit "stop".
        time_limit = std::numeric_limits<int>::max();
    } else if (has_movetime) {
        time_limit = movetime;
    } else if (has_clock) {
        const int my_time = (board.color_to_move == WHITE) ? wtime : btime;
        const int my_inc = (board.color_to_move == WHITE) ? winc : binc;
        time_limit = time_budget(my_time, my_inc, has_movestogo ? movestogo : 0, move_overhead);
    } else {
        // "go depth N" or bare "go": no time cap; the depth guard below runs
        // iterative deepening (bare "go" becomes an infinite-depth search).
        time_limit = std::numeric_limits<int>::max();
    }

    // Time-controlled searches (movetime/clock) arrive with no depth token, so
    // depth_limit is still 0 here. Iterative deepening needs a positive depth to
    // run at all, so default to an effectively-infinite depth and let time_limit
    // cut the search off. Without this, "go wtime/btime" or "go movetime"
    // returns the first move instantly.
    if (depth_limit == 0) depth_limit = UCI_INFINITE_DEPTH;

    search::stop_search = false;
    search::ponder_move = 0;
    // The time limit from "go ponder" applies once "ponderhit" arrives; until then
    // the engine ignores it.
    search::pondering = ponder;

    // Copy the board and last_move into the thread: the main loop may mutate the
    // member `board` via a later "position" command while the search runs.
    search_thread = std::thread(
        [this, board_copy = board, lm = last_move, depth_limit, time_limit]() mutable {
            const moves::Move best = search_func(board_copy, depth_limit, time_limit, lm);
            // UCI forbids bestmove while pondering, even if the search ended early.
            search::pondering.wait(true);
            std::cout << "bestmove " << moves::to_string(best, true);
            if (search::ponder_move != 0) std::cout << " ponder " << moves::to_string(search::ponder_move, true);
            std::cout << std::endl;
        });
}

void UCIHandler::handle_position(std::istringstream& is) {
    std::string token;
    is >> token;
    last_move = 0;

    if (token == "startpos") {
        board.reset_position();
    } else if (token == "fen") {
        std::string fen;
        std::string part;
        for (int i = 0; i < 6; i++) {
            is >> part;
            fen += part + " ";
        }
        board.load_fen_position(fen);
    }

    // If moves sent, play them
    is >> token;
    if (token == "moves") {
        std::string move_str;
        while (is >> move_str) {
            if (const moves::Move m = moves::parse_string_to_move(board, move_str); m != 0) {
                board.make_move(m);
                last_move = m;
            }
        }
    }
}

void UCIHandler::loop() {
    std::string line;

    while (std::getline(std::cin, line)) {
        std::istringstream is(line);
        std::string command;

        is >> command;
        if (command == "bench") {
            stop_and_join();
            // Engines that ignore max_depth (MCTS) can only benchmark on time.
            auto limit_type = supports_depth ? benchmark::LimitType::Depth : benchmark::LimitType::Time;
            int limit_value = supports_depth ? benchmark::DEFAULT_BENCH_DEPTH : benchmark::DEFAULT_BENCH_TIME_MS;

            if (std::string sub; is >> sub) {
                if (sub == "depth" && supports_depth) {
                    limit_type = benchmark::LimitType::Depth;
                    is >> limit_value;
                } else if (sub == "time") {
                    limit_type = benchmark::LimitType::Time;
                    is >> limit_value;
                } else {
                    std::cout << "usage: bench [depth N | time N]" << std::endl;
                    continue;
                }
            }
            benchmark::bench(search_func, limit_type, limit_value);
        }else if (command == "uci") {
            std::cout << "id name " << engine_name << std::endl;
            std::cout << "id author " << engine_author << std::endl;
            std::cout << "option name Hash type spin default 1024 min 128 max 16384" << std::endl;
            if (supports_threads)
                std::cout << "option name Threads type spin default 1 min 1 max 128" << std::endl;
            if (supports_multipv)
                std::cout << "option name MultiPV type spin default 1 min 1 max 256" << std::endl;
            if (supports_ponder)
                std::cout << "option name Ponder type check default false" << std::endl;
            std::cout << "option name Move Overhead type spin default " << DEFAULT_MOVE_OVERHEAD << " min 0 max 5000" << std::endl;
            std::cout << "uciok" << std::endl;
        }else if (command == "setoption") {
            // Option names can have spaces ("Move Overhead"): read words up to "value"
            std::string token, option_name;
            int value = 0;
            is >> token;
            while (is >> token && token != "value") {
                if (!option_name.empty()) option_name += ' ';
                option_name += token;
            }
            is >> value;

            if (option_name == "Hash") {
                // Resizing frees the table: only safe with no search running.
                stop_and_join();
                hash_option_func(value);
            } else if (option_name == "Threads" && supports_threads && threads_option_func) {
                // Resizing the worker pool is only safe with no search running.
                stop_and_join();
                threads_option_func(value);
            } else if (option_name == "MultiPV") {
                search::multipv = value < 1 ? 1 : value;
            } else if (option_name == "Move Overhead") {
                move_overhead = std::clamp(value, 0, 5000);
            }
        }else if (command == "isready") {
            std::cout << "readyok" << std::endl;
        }else if (command == "position") {
            handle_position(is);
        }else if (command == "ucinewgame") {
            // Clearing search state races a running search: stop it first.
            stop_and_join();
            if (new_game_func) new_game_func();
            board.reset_position();
        }else if (command == "go") {
            handle_go(is);
        }else if (command == "stop") {
            // Just signal; the search thread finishes and prints its bestmove,
            // and is reaped lazily by the next stop_and_join(). Keeps the loop
            // responsive to further commands.
            search::stop_search = true;
            end_pondering();
        }else if (command == "ponderhit") {
            // Restart the engine's clock before clearing the flag, so time checks
            // never see "not pondering" with the clock still set to the go command.
            if (search::pondering && ponder_hit_func) ponder_hit_func();
            end_pondering();
        }else if (command == "quit") {
            stop_and_join();
            break;
        }
    }
}


