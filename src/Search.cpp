#include "Search.h"
#include "MoveGen.h"
#include "Eval.h"

#include <algorithm>

namespace {
const int ORDER_VALUE[7] = { 0, 100, 320, 330, 500, 900, 20000 };
}

uint64_t perft(const Position& pos, int depth) {
    if (depth == 0) return 1;
    const std::vector<Move> moves = generateLegal(pos);
    if (depth == 1) return moves.size();          // leaf shortcut
    uint64_t nodes = 0;
    for (const Move& m : moves) {
        Position next = pos;
        next.makeMove(m);
        nodes += perft(next, depth - 1);
    }
    return nodes;
}

// MVV-LVA ordering: try the most promising moves first so alpha-beta prunes more.
// Capturing a valuable victim with a cheap attacker is examined earliest; quiet
// moves come last. Good ordering is what turns alpha-beta's theoretical speedup
// into a real one.
void Searcher::orderMoves(const Position& pos, std::vector<Move>& moves) const {
    auto key = [&](const Move& m) {
        int s = 0;
        if (m.captured != 0) {
            const int victim   = pieceType(m.captured);
            const int attacker = pieceType(pos.board[m.from]);
            s = 100000 + ORDER_VALUE[victim] * 16 - ORDER_VALUE[attacker];
        }
        if (m.promo) s += 90000 + ORDER_VALUE[m.promo];
        return s;
    };
    std::stable_sort(moves.begin(), moves.end(),
                     [&](const Move& a, const Move& b) { return key(a) > key(b); });
}

// ---- plain minimax (negamax form), NO pruning -------------------------------
int Searcher::minimax(const Position& pos, int depth, int ply) {
    ++nodes;
    if (depth == 0) return evaluate(pos);
    const std::vector<Move> moves = generateLegal(pos);
    if (moves.empty())                            // no moves => mate or stalemate
        return pos.inCheck(pos.side) ? -MATE + ply : 0;

    int best = -INF;
    for (const Move& m : moves) {
        Position next = pos;
        next.makeMove(m);
        best = std::max(best, -minimax(next, depth - 1, ply + 1));
    }
    return best;
}

// ---- alpha-beta, NO quiescence (same leaf as minimax, for a fair comparison) -
int Searcher::alphaBetaPlain(const Position& pos, int depth, int alpha, int beta, int ply) {
    ++nodes;
    if (depth == 0) return evaluate(pos);
    std::vector<Move> moves = generateLegal(pos);
    if (moves.empty())
        return pos.inCheck(pos.side) ? -MATE + ply : 0;
    orderMoves(pos, moves);

    int best = -INF;
    for (const Move& m : moves) {
        Position next = pos;
        next.makeMove(m);
        const int score = -alphaBetaPlain(next, depth - 1, -beta, -alpha, ply + 1);
        if (score > best) best = score;
        if (best > alpha) alpha = best;
        if (alpha >= beta) break;                 // beta cutoff: opponent won't allow this
    }
    return best;
}

// ---- the engine's real search: alpha-beta + quiescence ----------------------
int Searcher::alphaBeta(const Position& pos, int depth, int alpha, int beta, int ply) {
    ++nodes;
    if (depth == 0) return quiesce(pos, alpha, beta);
    std::vector<Move> moves = generateLegal(pos);
    if (moves.empty())
        return pos.inCheck(pos.side) ? -MATE + ply : 0;
    orderMoves(pos, moves);

    int best = -INF;
    for (const Move& m : moves) {
        Position next = pos;
        next.makeMove(m);
        const int score = -alphaBeta(next, depth - 1, -beta, -alpha, ply + 1);
        if (score > best) best = score;
        if (best > alpha) alpha = best;
        if (alpha >= beta) break;
    }
    return best;
}

// Quiescence: only descend through captures (and promotions) so we never read a
// static score in the middle of a capture sequence (the "horizon effect"). While
// in check we must consider every reply, so we don't stand pat in a checked node.
int Searcher::quiesce(const Position& pos, int alpha, int beta) {
    ++nodes;
    const bool checked = pos.inCheck(pos.side);

    if (!checked) {                               // stand-pat: option to not capture
        const int standPat = evaluate(pos);
        if (standPat >= beta) return beta;
        if (standPat > alpha) alpha = standPat;
    }

    std::vector<Move> moves = generateLegal(pos);
    if (moves.empty())
        return checked ? -MATE : 0;               // checkmate / stalemate
    orderMoves(pos, moves);

    for (const Move& m : moves) {
        if (!checked && !m.isCapture() && m.promo == 0) continue;  // quiet move: skip
        Position next = pos;
        next.makeMove(m);
        const int score = -quiesce(next, -beta, -alpha);
        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

// ---- root: choose the best move ---------------------------------------------
SearchResult Searcher::search(const Position& pos, int depth, bool useQuiescence) {
    nodes = 0;
    SearchResult result;
    std::vector<Move> moves = generateLegal(pos);
    if (moves.empty()) {                          // game over at the root
        result.score = pos.inCheck(pos.side) ? -MATE : 0;
        return result;
    }
    orderMoves(pos, moves);

    int alpha = -INF;
    const int beta = INF;
    int best = -INF;
    for (const Move& m : moves) {
        Position next = pos;
        next.makeMove(m);
        const int score = useQuiescence
            ? -alphaBeta(next, depth - 1, -beta, -alpha, 1)
            : -alphaBetaPlain(next, depth - 1, -beta, -alpha, 1);
        if (score > best) {
            best = score;
            result.best = m;
            result.hasMove = true;
        }
        if (best > alpha) alpha = best;
    }
    result.score = best;
    result.nodes = nodes;
    return result;
}
