#ifndef CHESSENGINE_NN_H
#define CHESSENGINE_NN_H
#include <torch/script.h>
#include <filesystem>
#include <ostream>
#include "board.h"
#include "io.h"
#include "utils.h"

namespace nn {
    struct Prediction {
        at::Tensor policy;
        float value;
    };

    // Mainly for debugging purposes
    inline std::string move_to_str(std::tuple<int, int, int> move) {
        auto [from, to, promo] = move;
        std::string s;
        s += sq_to_str(from) + sq_to_str(to);
        if (to < 8 || to > 56) {
            if (promo == QUEEN) s += " q"; // Knight
            else if (promo == 1) s += " n"; // Bishop
            else if (promo == 2) s += " b"; // Rook
            else if (promo == 3) s += " r"; // Queen
        }
        return s;
    }

    inline std::ostream& operator<<(std::ostream& os, const Prediction& pred) {
        os << "--- Neural Network Predictions ---\n";
        os << "Position Evaluation (Value): " << std::fixed << std::setprecision(4) << pred.value << "\n";
        os << "Top 10 Candidate Moves:\n";

        auto [values, indices] = pred.policy.cpu().topk(10);
        const auto v_ptr = values.data_ptr<float>();
        const auto i_ptr = indices.data_ptr<long>();

        for (int i = 0; i < 10; ++i) {
            const int idx = static_cast<int>(i_ptr[i]);
            const float score = v_ptr[i];

            const auto move = process_move(idx);

            os << "  " << std::setw(2) << i + 1 << ". "
               << std::setw(5) << move_to_str(move)
               << " (logit: " << std::setw(8) << score << ")\n";
        }
        os << "------------------------------";
        return os;
    }

    class ChessNet {
            bool loaded = false;
        public:
            torch::jit::script::Module model;
            bool load_model(const std::filesystem::path& path);
            Prediction predict(const Board& board);

            bool is_loaded() const {return this->loaded;}
    };
}

#endif //CHESSENGINE_NN_H