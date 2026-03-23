#include <iostream>
#include <sstream>
#include "uci.h"

#include "bench.h"
#include "config.h"
#include "evaluation.h"
#include "negamax.h"
#include "search_common.h"

UCIHandler::UCIHandler(
    const SearchCallback& s_func,
    const NewGameCallback& new_game_func,
    const UciHashOptionCallback& hash_option_func
    ) : search_func(s_func), new_game_func(new_game_func), hash_option_func(hash_option_func), last_move(0) {
    config::verbose = true;
    board.reset_position();
}

void UCIHandler::handle_go(std::istringstream& is) {
    search::stop_search = false;
    std::string token;
    int wtime = 0, btime = 0, winc = 0, binc = 0, movestogo = 40;
    bool has_movestogo = false;
    int depth_limit = negamax::DEPTH_LIMIT;

    while (is >> token) {
        if (token == "wtime") is >> wtime;
        else if (token == "btime") is >> btime;
        else if (token == "winc") is >> winc;
        else if (token == "binc") is >> binc;
        else if (token == "movestogo") {
            is >> movestogo;
            has_movestogo = true;
        }
        else if (token == "movetime") {
            int mt; is >> mt;
            const moves::Move best = search_func(board, depth_limit, mt, last_move);
            std::cout << "bestmove " << moves::to_string(best, true) << std::endl;
            return;
        }else if (token == "depth") {
            int dl; is >> dl;
            depth_limit = dl;
        }
    }

    const int my_time = (board.color_to_move == WHITE) ? wtime : btime;
    const int my_inc = (board.color_to_move == WHITE) ? winc : binc;
    int time_limit = 0;

    if (has_movestogo) {
        time_limit = my_time / (movestogo + 1);
    } else {
        time_limit = my_time / 40 + static_cast<int>(my_inc * 0.7);
    }

    const moves::Move best = search_func(board, depth_limit, time_limit, last_move);

    std::cout << "bestmove " << moves::to_string(best, true) << std::endl;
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
            int max_time = 95000;
            if (!(is >> max_time)) {
                max_time = 95000;
            }
            benchmark::bench(search_func, max_time);
        }else if (command == "uci") {
            std::cout << "id name " << config::name << std::endl;
            std::cout << "id author " << config::author << std::endl;
            std::cout << "option name Hash type spin default 1024 min 128 max 16384" << std::endl;
            std::cout << "uciok" << std::endl;
        }else if (command == "setoption") {
            std::string name_token, option_name, value_token;
            int value;
            is >> name_token >> option_name >> value_token >> value;

            if (option_name == "Hash") {
                hash_option_func(value);
            }
        }else if (command == "isready") {
            std::cout << "readyok" << std::endl;
        }else if (command == "position") {
            handle_position(is);
        }else if (command == "ucinewgame") {
            if (new_game_func) new_game_func();
            board.reset_position();
        }else if (command == "go") {
            handle_go(is);
        }else if (command == "stop") {
            search::stop_search = true;
        }else if (command == "quit") {
            break;
        }
    }
}


