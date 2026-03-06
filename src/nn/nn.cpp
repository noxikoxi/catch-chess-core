#include <ostream>
#include <torch/script.h>
#include <iostream>
#include "nn/nn.h"
#include "nn/io.h"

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
            const auto move_tuple = process_move_73(static_cast<int>(i_ptr[i]));
            display_list.push_back({move_to_str(move_tuple), v_ptr[i]});
        }
        print_results_table(os, "Raw Predictions", pred.value, display_list);
        return os;
    }

    std::ostream& operator<<(std::ostream& os, const Prediction& pred) {
        std::vector<MoveDisplay> display_list;

        // Create a temporary copy to avoid modifying the original Prediction
        std::vector sorted_policy(
            pred.legal_policy.begin(),
            pred.legal_policy.begin() + pred.n_moves // only legal moves
        );

        // Sort descending by probability
        std::ranges::sort(sorted_policy, [](const auto& a, const auto& b) {
            return a.second > b.second;
        });

        for (const auto&[move, move_pred] : sorted_policy) {
            display_list.push_back({moves::to_string(move), move_pred});
        }

        print_results_table(os, "Legal Filtered Predictions", pred.value, display_list);
        return os;
    }

    bool ChessNet::load_model(const std::filesystem::path &path, const torch::Device device) {
        try {
            model = torch::jit::load(path.string(), device);
            model.to(torch::kBFloat16);

            // Evaluation mode
            model.eval();
            loaded = true;
            this->device = device;

            // Logs
            std::cout << "Loaded model architecture:\n";
            for (const auto& param : model.named_parameters()) {
                std::cout << param.name
                          << " | shape: " << param.value.sizes()
                          << " | dtype: " << param.value.dtype()
                          << std::endl;
            }
            int64_t total_params = 0;
            for (const auto& param : model.parameters()) {
                total_params += param.numel();
            }
            std::cout << "Total params: " << total_params
                      << " (" << total_params * 4 / 1024 / 1024 << " MB FP32)"
                      << " (" << total_params * 2 / 1024 / 1024 << " MB BF16)"
                      << std::endl;

            return true;
        }
        catch (const c10::Error& e) {
            std::cerr << "Error loading the model: " << e.msg() << std::endl;
            return false;
        }
    }

    RawPrediction ChessNet::raw_predict(const Board &board) {
        const auto input = board_to_tensor(board).to(device);

        torch::NoGradGuard no_grad;

        // Forward Pass
        const std::vector<torch::jit::IValue> inputs = { input };
        const auto output = model.forward(inputs);

        const auto output_tuple = output.toTuple();

        const at::Tensor value_tensor = output_tuple->elements()[1].toTensor();
        const at::Tensor moves_left_tensor = output_tuple->elements()[2].toTensor();

        return {
            output_tuple->elements()[0].toTensor(),
            value_tensor.item<at::BFloat16>(),
            moves_left_tensor.item<at::BFloat16>(),
        };

    }

    // Returns only legal moves with score
    Prediction ChessNet::predict(Board &board) {
        auto [policy_tensor, moves_left, value] = raw_predict(board);
        auto legal_moves = moves::MoveList();
        Prediction res{};
        res.moves_left = moves_left * 200.0f; // It was normalized as / 200

        moves::generate_legal_moves(board, legal_moves);

        if (legal_moves.size() == 0) {
            res.value = board.is_in_check() ? -1.0f : 0.0f;
            res.n_moves = 0;
            return res;
        }

        const auto cpu_policy = policy_tensor.to(torch::kCPU).flatten();
        const auto* policy_data = cpu_policy.data_ptr<at::BFloat16>();

        res.value = value;
        res.n_moves = legal_moves.size();
        for (int i = 0; i < legal_moves.size(); ++i) {
            const auto move = legal_moves.moves[i];
            const auto idx = get_net_move_index_73(move);
            float logit = policy_data[idx];
            res.legal_policy[i] = {move, logit};
        }

        softmax_policy(res);

        return res;
    }

    std::array<Prediction, config::BATCH_SIZE> ChessNet::predict_batch(const std::array<Board *, config::BATCH_SIZE> &boards, const int count) {
        // Stack all board tensors
        auto input = torch::zeros({count, 20, 8, 8}, torch::kBFloat16);
        for (int i = 0; i < count; ++i) {
            input[i] = board_to_tensor(*boards[i]).squeeze(0); // Delete batch dimension
        }

        input = input.to(device);
        torch::NoGradGuard no_grad;

        const std::vector<torch::jit::IValue> inputs = { input };
        const auto output = model.forward(inputs).toTuple();

        const at::Tensor policy_batch = output->elements()[0].toTensor().to(torch::kCPU); // [count, moves_dim]
        const at::Tensor value_batch  = output->elements()[1].toTensor().to(torch::kCPU); // [count, 1]
        const at::Tensor moves_left_batch = output->elements()[2].toTensor().to(torch::kFloat32).to(torch::kCPU);

        std::array<Prediction, config::BATCH_SIZE> results;

        for (int i = 0; i < count; ++i) {
            auto legal_moves = moves::MoveList();
            moves::generate_legal_moves(*boards[i], legal_moves);

            Prediction res{};
            res.moves_left = moves_left_batch[i].item<at::BFloat16>() * 200.0f; // It was normalized as / 200

            if (legal_moves.size() == 0) {
                res.value = boards[i]->is_in_check() ? -1.0f : 0.0f;
                res.n_moves = 0;
                results[i] = res;
                continue;
            }

            res.value = value_batch[i].item<at::BFloat16>();
            res.n_moves = legal_moves.size();

            const bool flip = boards[i]->color_to_move == BLACK;

            const auto* policy_data = policy_batch[i].data_ptr<at::BFloat16>();
            for (int j = 0; j < legal_moves.size(); ++j) {
                const auto move = legal_moves.moves[j];

                int idx;
                if (flip) {
                    const auto mirrored_move = moves::mirror_move(move);
                    idx = get_net_move_index_73(mirrored_move);
                } else {
                    idx = get_net_move_index_73(move);
                }
                res.legal_policy[j] = { move, policy_data[idx] };
            }

            softmax_policy(res);
            results[i] = res;
        }

        return results;
    }
}
