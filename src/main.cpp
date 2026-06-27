// main.cpp — command-line front end for the chess engine.
//
//   chess demo                      scripted demonstration (perft, mate, pruning, selfplay)
//   chess perft   <depth> [fen]     count legal-move leaf nodes (correctness test)
//   chess bestmove <depth> [fen]    search and print the best move + evaluation
//   chess compare <depth> [fen]     minimax vs alpha-beta node counts (pruning win)
//   chess selfplay <depth> <plies>  the engine plays itself
//   chess play    <depth> [fen]     play against the engine (you are White)
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Position.h"
#include "MoveGen.h"
#include "Eval.h"
#include "Search.h"

namespace {

const char* START_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

// Render an engine score: mate distances are shown as "#N".
std::string scoreStr(int score) {
    if (score >  MATE - 1000) return "#" + std::to_string((MATE - score + 1) / 2);
    if (score < -MATE + 1000) return "#-" + std::to_string((MATE + score + 1) / 2);
    std::ostringstream os;
    os << (score >= 0 ? "+" : "") << score / 100.0;
    return os.str();
}

Position posFromArgsOrStart(int argc, char** argv, int firstFenArg) {
    Position p;
    if (argc > firstFenArg) {
        std::string fen;
        for (int i = firstFenArg; i < argc; ++i) fen += std::string(argv[i]) + " ";
        if (!p.setFromFEN(fen)) { std::cerr << "bad FEN; using start position\n"; p.setStart(); }
    } else {
        p.setStart();
    }
    return p;
}

void doPerft(const Position& pos, int maxDepth) {
    std::cout << "perft:\n";
    for (int d = 1; d <= maxDepth; ++d)
        std::cout << "  depth " << d << " : " << perft(pos, d) << " nodes\n";
}

void doBestMove(Position pos, int depth) {
    std::cout << pos.toString() << "\n\n";
    Searcher s;
    const SearchResult r = s.search(pos, depth);
    if (!r.hasMove) {
        std::cout << (pos.inCheck(pos.side) ? "Checkmate — no move.\n" : "Stalemate — no move.\n");
        return;
    }
    std::cout << "best move : " << r.best.uci()
              << "   eval " << scoreStr(r.score)
              << "   (" << r.nodes << " nodes, depth " << depth << ")\n";
}

void doCompare(const Position& pos, int depth) {
    std::cout << "Minimax vs alpha-beta at depth " << depth
              << " (identical result, fewer nodes is better):\n";
    Searcher a; const int s1 = a.minimax(pos, depth, 0);
    Searcher b; const int s2 = b.alphaBetaPlain(pos, depth, -INF, INF, 0);
    std::cout << "  plain minimax   : score " << s1 << "   nodes " << a.nodes << "\n";
    std::cout << "  alpha-beta      : score " << s2 << "   nodes " << b.nodes << "\n";
    if (a.nodes && b.nodes)
        std::cout << "  same score: " << (s1 == s2 ? "YES" : "NO")
                  << "   speedup: " << double(a.nodes) / double(b.nodes) << "x fewer nodes\n";
}

void doSelfplay(int depth, int plies) {
    Position p; p.setStart();
    std::cout << "Engine vs engine, depth " << depth << ":\n";
    for (int i = 0; i < plies; ++i) {
        if (generateLegal(p).empty()) {
            std::cout << (p.inCheck(p.side) ? "  checkmate.\n" : "  stalemate.\n");
            break;
        }
        Searcher s;
        const SearchResult r = s.search(p, depth);
        if (!r.hasMove) break;
        std::cout << "  " << (i / 2 + 1) << (p.side == WHITE ? ". " : "... ")
                  << r.best.uci() << "  (eval " << scoreStr(r.score) << ")\n";
        p.makeMove(r.best);
    }
    std::cout << "\n" << p.toString() << "\n";
}

void doPlay(Position pos, int depth) {
    std::cout << "You are White. Enter moves like 'e2e4' (promotion 'e7e8q'); "
                 "blank line to quit.\n\n";
    while (true) {
        std::cout << pos.toString() << "\n";
        std::vector<Move> legal = generateLegal(pos);
        if (legal.empty()) {
            std::cout << (pos.inCheck(pos.side) ? "Checkmate.\n" : "Stalemate.\n");
            return;
        }
        if (pos.side == WHITE) {
            std::cout << "\nyour move> ";
            std::string in;
            if (!std::getline(std::cin, in) || in.empty()) return;
            const Move* chosen = nullptr;
            for (const Move& m : legal) if (m.uci() == in) { chosen = &m; break; }
            if (!chosen) { std::cout << "illegal move, try again.\n\n"; continue; }
            pos.makeMove(*chosen);
        } else {
            Searcher s;
            const SearchResult r = s.search(pos, depth);
            std::cout << "\nengine plays " << r.best.uci()
                      << " (eval " << scoreStr(r.score) << ")\n\n";
            pos.makeMove(r.best);
        }
    }
}

// ---- scripted demonstration -------------------------------------------------
void runDemo() {
    std::cout << "================ CHESS ENGINE DEMONSTRATION ================\n\n";

    std::cout << "[1] LEGAL MOVE GENERATION — verified by perft (leaf-node counts\n"
                 "    matching published references proves castling, en passant,\n"
                 "    promotion, pins and check handling are all correct).\n";
    {
        Position start; start.setFromFEN(START_FEN);
        const uint64_t exp[] = {0, 20, 400, 8902, 197281};
        for (int d = 1; d <= 4; ++d) {
            const uint64_t got = perft(start, d);
            std::cout << "    start depth " << d << " : " << got
                      << " (expected " << exp[d] << ") "
                      << (got == exp[d] ? "OK" : "FAIL") << "\n";
        }
        Position kiwi;
        kiwi.setFromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        const uint64_t k3 = perft(kiwi, 3);
        std::cout << "    kiwipete depth 3 : " << k3 << " (expected 97862) "
                  << (k3 == 97862 ? "OK" : "FAIL") << "\n";
    }

    std::cout << "\n[2] EVALUATION + SEARCH find a forced mate (mate in 1):\n";
    {
        Position mate; mate.setFromFEN("6k1/5ppp/8/8/8/8/8/R6K w - - 0 1");
        Searcher s;
        const SearchResult r = s.search(mate, 3);
        std::cout << "    position: White Ra1, Kh1 vs Black Kg8, pawns f7 g7 h7\n";
        std::cout << "    engine plays " << r.best.uci()
                  << "  eval " << scoreStr(r.score)
                  << "  -> " << (r.best.uci() == "a1a8" ? "Ra8# (correct)" : "?") << "\n";
    }

    std::cout << "\n[3] ALPHA-BETA PRUNING — same answer as minimax, far fewer nodes:\n";
    {
        Position p; p.setFromFEN(START_FEN);
        doCompare(p, 4);
    }

    std::cout << "\n[4] THE ENGINE PLAYS ITSELF (depth 3, first 8 plies):\n";
    doSelfplay(3, 8);

    std::cout << "=============================================================\n";
}

int usage() {
    std::cout <<
        "Chess engine\n"
        "  chess demo\n"
        "  chess perft    <depth> [fen]\n"
        "  chess bestmove <depth> [fen]\n"
        "  chess compare  <depth> [fen]\n"
        "  chess selfplay <depth> <plies>\n"
        "  chess play     <depth> [fen]\n";
    return 1;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) { runDemo(); return 0; }
    const std::string cmd = argv[1];

    if (cmd == "demo") { runDemo(); return 0; }
    if (cmd == "perft" && argc >= 3)
        { doPerft(posFromArgsOrStart(argc, argv, 3), std::stoi(argv[2])); return 0; }
    if (cmd == "bestmove" && argc >= 3)
        { doBestMove(posFromArgsOrStart(argc, argv, 3), std::stoi(argv[2])); return 0; }
    if (cmd == "compare" && argc >= 3)
        { doCompare(posFromArgsOrStart(argc, argv, 3), std::stoi(argv[2])); return 0; }
    if (cmd == "selfplay" && argc == 4)
        { doSelfplay(std::stoi(argv[2]), std::stoi(argv[3])); return 0; }
    if (cmd == "play" && argc >= 3)
        { doPlay(posFromArgsOrStart(argc, argv, 3), std::stoi(argv[2])); return 0; }

    return usage();
}
