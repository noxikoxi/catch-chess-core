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
        int cache_hits = 0;
        auto& net = nn::ChessNet::get_instance();

        // Tree reuse
        if (persistent_root == nullptr || last_move == 0) {
            persistent_root = std::make_unique<Node>(nullptr, 0, 1.0f, 1);
        }else{
            if (const auto it = persistent_root->children.find(last_move); it != persistent_root->children.end()) {
                auto new_root = std::move(it->second);
                new_root->parent = nullptr;
                persistent_root = std::move(new_root);
            }else {
                // This move wasn't explored, start from empty root
                persistent_root = std::make_unique<Node>(nullptr, 0, 1.0f, 1);
            }
        }

        Node& root = *persistent_root;

        const auto start_time = std::chrono::steady_clock::now();
        while (std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - start_time).count() < max_time_ms) {

            // Collect leaves for batch
            std::array<Node*, config::BATCH_SIZE>  leaf_nodes;
            std::array<Board,  config::BATCH_SIZE> leaf_boards;
            std::array<bool,   config::BATCH_SIZE> from_cache;
            std::array<nn::Prediction, config::BATCH_SIZE> predictions;

            std::array<Board*, config::BATCH_SIZE> boards_to_eval;
            int eval_count = 0;

            for (int b = 0; b < config::BATCH_SIZE; ++b) {
                Node* node = &root;
                leaf_boards[b] = board;

                // Selection
                while (!node->children.empty()) {
                    node = select_best_child(node);
                    leaf_boards[b].make_move(node->move);
                }

                leaf_nodes[b] = node;

                // Check if position is in cache
                if (tt::table.get(leaf_boards[b].hash(), predictions[b])) {
                    // Data is now safely copied from TT into current_pred
                    from_cache[b] = true;
                }else {
                    from_cache[b] = false;
                    ++cache_hits;
                    boards_to_eval[eval_count++] = &leaf_boards[b];

                    // Virtual loss - used so next iterations would choose other node
                    node->visits += 1;
                    node->value_sum -= 1.0f;
                }
            }

            // Batch evaluation
            if (eval_count > 0) {
                auto batch_results = net.predict_batch(boards_to_eval, eval_count);

                int result_idx = 0;
                for (int b = 0; b < config::BATCH_SIZE; ++b) {
                    if (!from_cache[b]) {
                        predictions[b] = batch_results[result_idx++];
                        tt::table.store(leaf_boards[b].hash(), predictions[b]);
                    }
                }
            }

            // Expand + Backpropagation
            for (int b = 0; b < config::BATCH_SIZE; ++b) {
                Node* node = leaf_nodes[b];
                const auto& pred = predictions[b];

                // Remove Virtual Loss
                if (!from_cache[b]) {
                    node->visits -= 1;
                    node->value_sum += 1.0f;
                }

                // Expand only if another leaf didn't do this in batch
                if (node->children.empty()) {
                    for (size_t i = 0; i < pred.n_moves; ++i) {
                        auto& [move, prob] = pred.legal_policy[i];
                        node->children[move] = std::make_unique<Node>(
                            node, move, prob, node->depth + 1);
                    }
                }

                if (node->depth > search::max_seldepth)
                    search::max_seldepth = node->depth;

                // Backprop
                float value = pred.value;
                while (node != nullptr) {
                    ++search::nodes;
                    ++node->visits;
                    node->value_sum += value;
                    value = -value; // Opponent perspective
                    node = node->parent;
                }
            }
        }

        const auto best_move_node = get_most_visited_node(root);

        if (config::verbose) {
            const U64 nps = search::nodes * 1000 / max_time_ms;

            nn::Prediction best_pred{};
            tt::table.get(board.hash(), best_pred);

            std::cout << "info seldepth " << search::max_seldepth;
            std::cout << " nodes " << search::nodes << " nps " << nps;
            std::cout << " scores cp " << best_move_node->get_q() << std::endl;

            std::cout << "info string cache_hit " << cache_hits
                << " hit_rate " << (cache_hits * 100 / search::nodes) << "%"
                << " moves_left " << static_cast<int>(best_pred.moves_left)
                << std::endl;
        }

        return best_move_node->move;
    }
}
