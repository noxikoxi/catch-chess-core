#ifndef CHESSENGINE_NN_H
#define CHESSENGINE_NN_H
#include <filesystem>
#include "board.h"
#include "nn/io.h"
#include "utils.h"

namespace nn {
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

    std::ostream& operator<<(std::ostream& os, const RawPrediction& pred);
    std::ostream& operator<<(std::ostream& os, const Prediction& pred);

    class ChessNet {
        // private constructor
        ChessNet() = default;
        bool loaded = false;
        torch::jit::script::Module model;
        torch::Device device = torch::kCPU;

        size_t batch_size = 0;
        bool initialized = false;
        std::unique_ptr<Prediction[]> predictions;

        explicit ChessNet(const size_t batch_size) : predictions(std::make_unique<Prediction[]>(batch_size)){};

        public:
            ChessNet& operator=(const ChessNet&) = delete;
            static inline ChessNet* instance = nullptr;

            static void init(const size_t size) {
                if (!instance) instance = new ChessNet(size);
            }

            bool load_model(const std::filesystem::path& path, torch::Device device);
            // May be useful for debugging
            RawPrediction raw_predict(const Board& board);

            Prediction predict(Board& board);
            std::span<const Prediction> predict_batch(std::span<Board* const> boards, size_t count);

            bool is_loaded() const {return this->loaded;}
    };
}

#endif //CHESSENGINE_NN_H