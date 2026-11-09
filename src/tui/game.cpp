#include "game.h"

#include <algorithm>
#include <sstream>

#include "bitboard.h"

namespace tui {
    bool is_over(const GameResult result) {
        return result != GameResult::Ongoing;
    }

    std::string describe(const GameResult result) {
        switch (result) {
            case GameResult::Ongoing: return "Game in progress";
            case GameResult::WhiteWinsByMate: return "Checkmate - White wins";
            case GameResult::BlackWinsByMate: return "Checkmate - Black wins";
            case GameResult::DrawByStalemate: return "Draw by stalemate";
            case GameResult::DrawByRepetition: return "Draw by threefold repetition";
            case GameResult::DrawByFiftyMoves: return "Draw by the 50-move rule";
            case GameResult::DrawByInsufficientMaterial: return "Draw by insufficient material";
        }
        return "";
    }

    Game::Game() {
        reset();
    }

    void Game::reset() {
        board_.reset_position();
        history_.clear();
        start_fullmove_ = 1;
        start_color_ = WHITE;
    }

    void Game::load_fen(const std::string& fen) {
        board_.load_fen_position(fen);
        history_.clear();
        start_color_ = static_cast<COLOR>(board_.color_to_move);

        std::istringstream fields(fen);
        std::string field;
        start_fullmove_ = 1;
        for (int i = 0; i < 6 && fields >> field; ++i) {
            if (i == 5) start_fullmove_ = std::max(1, std::stoi(field));
        }
    }

    bool Game::is_valid_fen(const std::string& fen) {
        std::istringstream fields(fen);
        std::string placement, colour, castling = "-", en_passant = "-";
        if (!(fields >> placement >> colour)) return false;
        fields >> castling >> en_passant;

        int rank_count = 1, files = 0, white_kings = 0, black_kings = 0;
        for (const char c : placement) {
            if (c == '/') {
                if (files != 8) return false;
                ++rank_count;
                files = 0;
            } else if (c >= '1' && c <= '8') {
                files += c - '0';
            } else if (std::string("pnbrqkPNBRQK").find(c) != std::string::npos) {
                ++files;
                white_kings += c == 'K';
                black_kings += c == 'k';
            } else {
                return false;
            }
            if (files > 8) return false;
        }
        if (rank_count != 8 || files != 8 || white_kings != 1 || black_kings != 1) return false;
        if (colour != "w" && colour != "b") return false;
        if (castling != "-" && castling.find_first_not_of("KQkq") != std::string::npos) return false;
        if (en_passant != "-" && (en_passant.size() != 2 || en_passant[0] < 'a' || en_passant[0] > 'h' ||
                                  (en_passant[1] != '3' && en_passant[1] != '6'))) return false;

        Board b;
        b.load_fen_position(fen);
        const auto waiting = static_cast<COLOR>(b.color_to_move ^ 1);
        return !b.is_square_attacked(static_cast<SQUARE>(b.king_sq[waiting]), static_cast<COLOR>(b.color_to_move));
    }

    moves::MoveList Game::legal_moves() {
        moves::MoveList list;
        moves::generate_legal_moves(board_, list);
        return list;
    }

    moves::Move Game::find_move(const SQUARE from, const SQUARE to, const PIECE_TYPE promotion) {
        for (const auto m : legal_moves()) {
            if (moves::get_from(m) != from || moves::get_to(m) != to) continue;
            const PIECE_TYPE promoted = moves::get_promoted_piece(moves::get_flag(m));
            if (promoted == NO_PIECE || promoted == promotion) return m;
        }
        return 0;
    }

    bool Game::is_promotion(const SQUARE from, const SQUARE to) {
        for (const auto m : legal_moves()) {
            if (moves::get_from(m) == from && moves::get_to(m) == to &&
                moves::get_promoted_piece(moves::get_flag(m)) != NO_PIECE) return true;
        }
        return false;
    }

    void Game::play(const moves::Move move) {
        board_.make_move(move);
        history_.push_back(move);
    }

    bool Game::undo() {
        if (history_.empty()) return false;
        board_.unmake_move(history_.back());
        history_.pop_back();
        return true;
    }

    Board Game::board_at(const size_t ply) const {
        Board b = board_;
        for (size_t i = history_.size(); i > ply; --i) b.unmake_move(history_[i - 1]);
        return b;
    }

    GameResult Game::result() {
        if (legal_moves().size() == 0) {
            if (!board_.is_in_check()) return GameResult::DrawByStalemate;
            return side_to_move() == WHITE ? GameResult::BlackWinsByMate : GameResult::WhiteWinsByMate;
        }
        if (board_.is_fifty_moves()) return GameResult::DrawByFiftyMoves;
        // count = earlier occurrences, so 2 means this is the third.
        if (board_.is_repetition(2)) return GameResult::DrawByRepetition;
        if (insufficient_material()) return GameResult::DrawByInsufficientMaterial;
        return GameResult::Ongoing;
    }

    bool Game::insufficient_material() const {
        for (const COLOR c : {WHITE, BLACK}) {
            if (board_.get_piece_bitboard(c, PAWN) || board_.get_piece_bitboard(c, ROOK) ||
                board_.get_piece_bitboard(c, QUEEN)) return false;
        }

        const U64 white_minors = board_.get_piece_bitboard(WHITE, KNIGHT) | board_.get_piece_bitboard(WHITE, BISHOP);
        const U64 black_minors = board_.get_piece_bitboard(BLACK, KNIGHT) | board_.get_piece_bitboard(BLACK, BISHOP);
        const int minors = count_bits(white_minors) + count_bits(black_minors);
        if (minors <= 1) return true;

        // One bishop each, both on the same square colour.
        const U64 white_bishops = board_.get_piece_bitboard(WHITE, BISHOP);
        const U64 black_bishops = board_.get_piece_bitboard(BLACK, BISHOP);
        if (minors == 2 && count_bits(white_bishops) == 1 && count_bits(black_bishops) == 1) {
            const auto square_colour = [](const U64 bb) {
                const int sq = get_lsb_index(bb);
                return (sq / 8 + sq % 8) % 2;
            };
            return square_colour(white_bishops) == square_colour(black_bishops);
        }
        return false;
    }
}
