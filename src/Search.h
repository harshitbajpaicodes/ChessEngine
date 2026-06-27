// Search.h — minimax, alpha-beta, quiescence, and the root driver.
#ifndef SEARCH_H
#define SEARCH_H

#include <cstdint>
#include <vector>
#include "Position.h"
#include "Types.h"

constexpr int INF  = 2000000;
constexpr int MATE = 1000000;     // mate score; adjusted by ply so faster mates win

struct SearchResult {
    Move     best;
    int      score = 0;           // centipawns, from side-to-move's perspective
    uint64_t nodes = 0;
    bool     hasMove = false;
};

// perft: count leaf nodes at the given depth. The gold-standard correctness test
// for a move generator — if these match the known reference counts, generation
// (castling, en passant, promotion, pins, checks) is correct.
uint64_t perft(const Position& pos, int depth);

class Searcher {
public:
    uint64_t nodes = 0;           // reset by each top-level call

    // ---- the two algorithms the project calls for, kept separate so their cost
    // can be compared directly. Both use the SAME leaf evaluation (plain static
    // eval at depth 0), so they return the SAME value — only the node counts
    // differ, which is exactly the point pruning demonstrates. ----
    int minimax(const Position& pos, int depth, int ply);                       // no pruning
    int alphaBetaPlain(const Position& pos, int depth, int alpha, int beta, int ply);

    // The engine's real search: alpha-beta + a quiescence search at the leaves
    // (resolves pending captures so the static eval isn't read mid-trade).
    int alphaBeta(const Position& pos, int depth, int alpha, int beta, int ply);
    int quiesce(const Position& pos, int alpha, int beta);

    // Root driver: pick the best move at the given depth. useQuiescence=true uses
    // the full engine search; false uses plain alpha-beta (for fair comparison).
    SearchResult search(const Position& pos, int depth, bool useQuiescence = true);

private:
    void orderMoves(const Position& pos, std::vector<Move>& moves) const;
};

#endif // SEARCH_H
