#include "config.h"
#include "nn/mcts.h"
#include "nn/nn.h"
#include "nn/transposition_table_mcts.h"
#include "search_common.h"

namespace mcts {
    // Curiosity weight
    constexpr float c_puct = 2.0f;

    struct Node {
        Node* parent;
        const moves::Move move;
        std::map<moves::Move, std::unique_ptr<Node>> children;

        // stats
        U64 visits = 0;
        float value_sum = 0;
        // probability to choose this move (from nn)
        float net_p = 0.0f;
        int depth = 0;

        // q represents knowledge (how good, in average, this position is)
        [[nodiscard]] float get_q() const {
            return visits > 0 ? value_sum / visits : 0.0f;
        }

        Node(Node* p, const moves::Move m, const float pct, const int depth) : parent(p), move(m), net_p(pct), depth(depth) {}
    };

    // Global state for tree reuse
    std::unique_ptr<Node> persistent_root = nullptr;

    Node* get_most_visited_node(const Node& node) {
        if (node.children.empty()) return nullptr;

        const auto best_it = std::ranges::max_element(node.children,
        [](const auto& a, const auto& b) {
            return a.second->visits < b.second->visits;
        });

        return best_it->second.get();
    }

    Node* select_best_child(const Node* parent) {
        // low visit count, high probability of a move being good, high position value
        float best_score = -std::numeric_limits<float>::infinity();
        Node* best_node = nullptr;

        const float sqrt_n_parent = std::sqrt(static_cast<float>(parent->visits));

        for (const auto &child: parent->children | std::views::values) {
            // Average position value, perspective for opponent
            const float q_perspective = (child->visits > 0) ? -child->get_q() : 0.0f;

            // Curiosity (to explore, unvisited nodes)
            const float u_value = c_puct * child->net_p * (sqrt_n_parent / (child->visits + 1.0f));

            if (const auto score = q_perspective + u_value; score > best_score) {
                best_score = score;
                best_node = child.get();
            }
        }
        return best_node;
    }

    // It's more like a PUCT (Predictor + Upper Confidence Bound tree search)
    moves::Move mcts_search(const Board &board, [[maybe_unused]] const int max_depth, const int max_time_ms, const moves::Move last_move) {
        search::nodes = 0;
        search::max_seldepth = 0;
        Node root(nullptr, 0, 1.0f, 1);
        const auto start_time = std::chrono::steady_clock::now();

        auto& net = nn::ChessNet::instance;

        while (std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - start_time).count() < max_time_ms) {

            Node* node = &root;
            Board sim_board = board;

            // Selection
            while (!node->children.empty()) {
                node = select_best_child(node);
                sim_board.make_move(node->move);
            }

            // Check if position in cache
            nn::Prediction current_pred{};
            const auto board_hash = sim_board.hash();
            if (tt::table.get(board_hash, current_pred)) {
                // Data is now safely copied from TT into current_pred
            }else {
                current_pred = net->predict(sim_board);
                tt::table.store(board_hash, current_pred);
            }

            // Expand & Explore

            auto [value, legal_policy, n_moves] = current_pred;
            for (size_t i =0; i < n_moves; ++i) {
                const auto [move, prob] = legal_policy[i];
                node->children[move] = std::make_unique<Node>(node, move, prob, node->depth + 1);
            }

            if (node->depth > search::max_seldepth) {
                search::max_seldepth = node->depth;
            }

            // Backpropagation
            while (node != nullptr) {
                ++search::nodes;
                ++node->visits;
                node->value_sum += value;
                value = -value; // Opponent perspective
                node = node->parent;
            }
               }

        const auto best_move_node = get_most_visited_node(root);

        if (config::verbose) {
            const U64 nps = search::nodes * 1000 / max_time_ms;

            std::cout << "info seldepth " << search::max_seldepth;
            std::cout << " nodes " << search::nodes << " nps " << nps;
            std::cout << " scores cp " << best_move_node->get_q() << std::endl;
        }

        return best_move_node->move;
    }
}
