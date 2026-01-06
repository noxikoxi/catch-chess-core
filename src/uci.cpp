#include <iostream>
#include <sstream>
#include "uci.h"
#include "config.h"
#include "search.h"

UCIHandler::UCIHandler() {
    config::verbose = true;
    board.reset_position();
}

void UCIHandler::handle_go(std::istringstream& is) {
    std::string token;
    int time_limit = 2000;
    int depth_limit = search::DEPTH_LIMIT;

    while (is >> token) {
        if (token == "wtime" && board.color_to_move == WHITE) {
            int wtime; is >> wtime;
            time_limit = wtime / 40; // Use 1/40 of remaining time
        } else if (token == "btime" && board.color_to_move == BLACK) {
            int btime; is >> btime;
            time_limit = btime / 40;
        } else if (token == "movetime") {
            is >> time_limit;
        } else if (token == "depth") {
            is >> depth_limit;
        }
    }

    // Save some time in each move
    time_limit -= 100;
    if (time_limit < 0) time_limit = 100;

    const moves::Move best = search::find_best_move(board, depth_limit, time_limit);

    std::cout << "bestmove " << moves::to_string(best, true) << std::endl;
}

void UCIHandler::handle_position(std::istringstream& is) {
    std::string token;
    is >> token;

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

        if (command == "uci") {
            std::cout << "id name " << config::name << std::endl;
            std::cout << "id author " << config::author << std::endl;
            std::cout << "uciok" << std::endl;
        }else if (command == "isready") {
            std::cout << "readyok" << std::endl;
        }else if (command == "position") {
            handle_position(is);
        }else if (command == "uicnewgame") {
            tt::table.clear();
            search::clear_history();
        }else if (command == "go") {
            handle_go(is);
        }else if (command == "stop") {
            search::stop_search = true;
        }else if (command == "quit") {
            break;
        }
    }
}


