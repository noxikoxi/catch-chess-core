#include "mcts.h"

#include "config.h"
#include "nn.h"
#include "search_common.h"

namespace mcts {
    moves::Move find_best_move(Board &board, const int max_depth, const int max_time_ms) {
        auto& net = nn::ChessNet::get_instance();
        auto [value, legal_policy] = net.predict(board);

        // O(n)
        const auto best_it = std::ranges::max_element(legal_policy,
            [](const auto& a, const auto& b) {
                return a.second < b.second;
            });

        if (config::verbose) {
            const int cp_score = static_cast<int>(value * 1000.0f);
            std::cout << "info depth 1 score cp " << cp_score
              << " nodes " << search::nodes
              << " nps " << 0
              << " pv " << moves::to_string(best_it->first, true)
              << std::endl;
        }

        return best_it->first;
    }
}
