#include "MoveGen.h"

namespace {

const int KNIGHT_DIRS[8] = { 31, 33, 14, 18, -31, -33, -14, -18 };
const int KING_DIRS[8]   = { 16, -16, 1, -1, 15, 17, -15, -17 };
const int BISHOP_DIRS[4] = { 15, 17, -15, -17 };
const int ROOK_DIRS[4]   = { 16, -16, 1, -1 };

// Append a normal (non-pawn-special) move, recording any captured piece.
void add(std::vector<Move>& out, const Position& pos, int from, int to) {
    Move m; m.from = from; m.to = to; m.captured = pos.board[to];
    out.push_back(m);
}

// Append the four promotion choices for a pawn reaching the last rank.
void addPromotions(std::vector<Move>& out, const Position& pos, int from, int to) {
    for (int pt : { QUEEN, ROOK, BISHOP, KNIGHT }) {
        Move m; m.from = from; m.to = to; m.promo = pt; m.captured = pos.board[to];
        out.push_back(m);
    }
}

void genPawn(std::vector<Move>& out, const Position& pos, int from) {
    const int us = pos.side;
    const int fwd       = us == WHITE ? 16 : -16;
    const int startRank = us == WHITE ? 1 : 6;
    const int lastRank  = us == WHITE ? 7 : 0;

    // Single (and double) push onto empty squares.
    const int one = from + fwd;
    if (onBoard(one) && pos.board[one] == 0) {
        if (rankOf(one) == lastRank) addPromotions(out, pos, from, one);
        else {
            add(out, pos, from, one);
            const int two = one + fwd;
            if (rankOf(from) == startRank && pos.board[two] == 0) {
                Move m; m.from = from; m.to = two; m.isDoublePush = true;
                out.push_back(m);
            }
        }
    }
    // Captures, including en passant.
    for (int d : { fwd - 1, fwd + 1 }) {
        const int to = from + d;
        if (!onBoard(to)) continue;
        if (pos.board[to] != 0 && pieceColor(pos.board[to]) == -us) {
            if (rankOf(to) == lastRank) addPromotions(out, pos, from, to);
            else add(out, pos, from, to);
        } else if (to == pos.ep) {                // capture the passed pawn
            Move m; m.from = from; m.to = to; m.isEnPassant = true;
            m.captured = static_cast<int>(-us * PAWN);
            out.push_back(m);
        }
    }
}

void genStep(std::vector<Move>& out, const Position& pos, int from, const int dirs[8]) {
    const int us = pos.side;
    for (int i = 0; i < 8; ++i) {
        const int to = from + dirs[i];
        if (!onBoard(to)) continue;
        if (pos.board[to] == 0 || pieceColor(pos.board[to]) == -us) add(out, pos, from, to);
    }
}

void genSlide(std::vector<Move>& out, const Position& pos, int from,
              const int dirs[4], int ndirs) {
    const int us = pos.side;
    for (int i = 0; i < ndirs; ++i) {
        for (int to = from + dirs[i]; onBoard(to); to += dirs[i]) {
            if (pos.board[to] == 0) { add(out, pos, from, to); continue; }
            if (pieceColor(pos.board[to]) == -us) add(out, pos, from, to);  // capture
            break;                                                          // blocked
        }
    }
}

void genCastling(std::vector<Move>& out, const Position& pos) {
    const int us = pos.side;
    // May not castle out of, through, or into check; intervening squares empty.
    if (pos.inCheck(us)) return;
    const int rank = us == WHITE ? 0 : 7;
    const int e = makeSq(4, rank);
    const int kRight = us == WHITE ? C_WK : C_BK;
    const int qRight = us == WHITE ? C_WQ : C_BQ;

    if (pos.castling & kRight) {
        const int f = makeSq(5, rank), g = makeSq(6, rank);
        if (pos.board[f] == 0 && pos.board[g] == 0 &&
            !pos.isAttacked(f, -us) && !pos.isAttacked(g, -us)) {
            Move m; m.from = e; m.to = g; m.isCastle = true; out.push_back(m);
        }
    }
    if (pos.castling & qRight) {
        const int d = makeSq(3, rank), c = makeSq(2, rank), b = makeSq(1, rank);
        if (pos.board[d] == 0 && pos.board[c] == 0 && pos.board[b] == 0 &&
            !pos.isAttacked(d, -us) && !pos.isAttacked(c, -us)) {
            Move m; m.from = e; m.to = c; m.isCastle = true; out.push_back(m);
        }
    }
}

} // namespace

std::vector<Move> generatePseudoLegal(const Position& pos) {
    std::vector<Move> out;
    out.reserve(48);
    const int us = pos.side;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        const int p = pos.board[sq];
        if (p == 0 || pieceColor(p) != us) continue;
        switch (pieceType(p)) {
            case PAWN:   genPawn(out, pos, sq); break;
            case KNIGHT: genStep(out, pos, sq, KNIGHT_DIRS); break;
            case KING:   genStep(out, pos, sq, KING_DIRS); break;
            case BISHOP: genSlide(out, pos, sq, BISHOP_DIRS, 4); break;
            case ROOK:   genSlide(out, pos, sq, ROOK_DIRS, 4); break;
            case QUEEN:  genSlide(out, pos, sq, BISHOP_DIRS, 4);
                         genSlide(out, pos, sq, ROOK_DIRS, 4); break;
        }
    }
    genCastling(out, pos);
    return out;
}

std::vector<Move> generateLegal(const Position& pos) {
    const int us = pos.side;
    std::vector<Move> legal;
    legal.reserve(48);
    for (const Move& m : generatePseudoLegal(pos)) {
        Position next = pos;          // copy-make: original is never disturbed
        next.makeMove(m);
        if (!next.isAttacked(next.kingSquare(us), -us))  // our king safe afterwards?
            legal.push_back(m);
    }
    return legal;
}
