#include "search.h"
#include "evaluation.h"
#include "moves.h"
#include "transposition_table.h"

constexpr int MATE_VALUE = 30000;
constexpr int MATE_THRESHOLD = 29000;

inline int score_to_tt(const int score, const int ply) {
    if (score > MATE_THRESHOLD)  return score + ply;
    if (score < -MATE_THRESHOLD) return score - ply;
    return score;
}

inline int score_from_tt(const int score, const int ply) {
    if (score > MATE_THRESHOLD)  return score - ply;
    if (score < -MATE_THRESHOLD) return score + ply;
    return score;
}

int negamax(Board &b, const int depth, const int ply, int alpha, const int beta) {
    const int old_alpha = alpha;
    if (const TTEntry* entry = tt::table.get(b.hash()); entry != nullptr && entry->depth >= depth) {
        const int tt_score = score_from_tt(entry->score, ply);

        if (entry->flag == HashFlag::EXACT) {return tt_score;}
        if (entry->flag == HashFlag::ALPHA && tt_score <= alpha) {return alpha;}
        if (entry->flag == HashFlag::BETA && tt_score >= beta) {return beta;}
    }

    if (depth == 0) {
        return evaluate_board(b);
    }

    moves::MoveList list;
    moves::generate_legal_moves(b, list);

    if (list.size() == 0) { // No legal moves, game over
        if (b.is_square_attacked(b.king_sq[b.color_to_move], static_cast<COLOR>(b.color_to_move ^ 1))) {
            return -MATE_VALUE + ply;
        }
        return 0; // Pat
    }

    moves::Move best_move = 0;
    int best_score = -MATE_VALUE - 1;

    // main loop
    for (const auto& m : list) {
        b.make_move(m);
        const int score = -negamax(b, depth - 1, ply + 1,  -beta, -alpha);
        b.undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }

        if (score >= beta) {
            tt::table.store(b.hash(), depth, score_to_tt(beta, ply), HashFlag::BETA, m);
            return beta;
        }
        if (score > alpha) {
            alpha = score;
        }
    }

    HashFlag flag;
    if (best_score <= old_alpha) flag = HashFlag::ALPHA;
    else if (best_score >= beta) flag = HashFlag::BETA;
    else flag = HashFlag::EXACT;

    tt::table.store(b.hash(), depth, score_to_tt(best_score, ply), flag, best_move);

    return best_score;
}

moves::Move find_best_move(Board &b, const int depth) {
    negamax(b, depth, 0, -MATE_THRESHOLD-1, MATE_THRESHOLD+1);
    if (const TTEntry* entry = tt::table.get(b.hash()); entry != nullptr) {
        return entry->best_move;
    }

    return 0;
}
