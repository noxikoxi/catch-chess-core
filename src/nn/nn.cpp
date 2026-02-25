#include "nn.h"
#include "io.h"
#include <ostream>
#include <torch/script.h>
#include <iostream>

namespace nn {
    struct MoveDisplay {
        std::string move_str;
        float score;
    };

    void print_results_table(std::ostream& os, const std::string& title, const float value, const std::vector<MoveDisplay>& top_moves) {
        os << "--- Neural Network " << title << " ---\n";
        os << "Position Evaluation (Value): " << std::fixed << std::setprecision(4) << value << "\n";
        os << "Top Candidates:\n";

        for (size_t i = 0; i < top_moves.size(); ++i) {
            os << "  " << std::setw(2) << i + 1 << ". "
               << std::setw(8) << top_moves[i].move_str
               << " (score: " << std::setw(8) << top_moves[i].score << ")\n";
        }
        os << "------------------------------\n";
    }

    std::ostream& operator<<(std::ostream& os, const RawPrediction& pred) {
        std::vector<MoveDisplay> display_list;

        // LibTorch topk
        const auto flattened = pred.policy.cpu().flatten();
        const int k = std::min<int>(10, flattened.size(0));
        auto [values, indices] = flattened.topk(k);
        const auto v_ptr = values.data_ptr<float>();
        const auto i_ptr = indices.data_ptr<long>();

        for (int i = 0; i < values.size(0); ++i) {
            const auto move_tuple = process_move(static_cast<int>(i_ptr[i]));
            display_list.push_back({move_to_str(move_tuple), v_ptr[i]});
        }
        print_results_table(os, "Raw Predictions", pred.value, display_list);
        return os;
    }

    std::ostream& operator<<(std::ostream& os, const Prediction& pred) {
        std::vector<MoveDisplay> display_list;

        auto sorted_policy = pred.legal_policy;
        std::ranges::sort(sorted_policy,
                          [](const auto& a, const auto& b) { return a.second > b.second; });

        for (size_t i = 0; i < sorted_policy.size(); ++i) {
            display_list.push_back({moves::to_string(sorted_policy[i].first), sorted_policy[i].second});
        }

        print_results_table(os, "Legal Filtered Predictions", pred.value, display_list);
        return os;
    }

    bool ChessNet::load_model(const std::filesystem::path &path) {
        try {
            model = torch::jit::load(path);

            // Evaluation mode
            model.eval();

            // Transfer to GPU if possible
            if (torch::cuda::is_available()) {
                model.to(at::kCUDA);
                std::cout << "Model loaded on GPU." << std::endl;
            } else {
                std::cout << "Model loaded on CPU." << std::endl;
            }
            loaded = true;
            return true;
        }
        catch (const c10::Error& e) {
            std::cerr << "Error loading the model: " << e.msg() << std::endl;
            return false;
        }
    }

    RawPrediction ChessNet::raw_predict(const Board &board) {
        const auto input = board_to_tensor(board);

        torch::NoGradGuard no_grad;

        // Forward Pass
        const std::vector<torch::jit::IValue> inputs = { input };
        const auto output = model.forward(inputs);

        const auto output_tuple = output.toTuple();

        const at::Tensor value_tensor = output_tuple->elements()[1].toTensor();

        return {
            output_tuple->elements()[0].toTensor(),
            value_tensor.item<float>()
        };

    }

    // Returns only legal moves with score
    Prediction ChessNet::predict(Board &board) {
        auto [policy_tensor, value] = raw_predict(board);
        auto legal_moves = moves::MoveList();
        auto results = Prediction();

        moves::generate_legal_moves(board, legal_moves);

        const auto cpu_policy = policy_tensor.to(torch::kCPU).flatten();
        const float* policy_data = cpu_policy.data_ptr<float>();

        results.value = value;
        for (const auto move : legal_moves) {
            const auto idx = get_net_move_index(move);
            float logit = policy_data[idx];
            results.legal_policy.push_back({move, logit});
        }

        softmax_policy(results);

        return results;
    }
}
