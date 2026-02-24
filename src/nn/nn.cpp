#include "nn.h"
#include "io.h"
#include <iostream>
#include <vector>

namespace nn {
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

    Prediction ChessNet::predict(const Board &board) {
        if (!loaded) {
            throw std::runtime_error("Model not loaded.");
        }
        auto input = board_to_tensor(board);

        torch::NoGradGuard no_grad;

        // Forward Pass
        std::vector<torch::jit::IValue> inputs = { input };
        auto output = model.forward(inputs);

        auto output_tuple = output.toTuple();

        at::Tensor policy_tensor = output_tuple->elements()[0].toTensor();
        at::Tensor value_tensor = output_tuple->elements()[1].toTensor();

        return {
            policy_tensor,
            value_tensor.item<float>()
        };

    }
}
