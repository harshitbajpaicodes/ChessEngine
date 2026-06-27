// Types.h — board representation primitives shared across the engine.
//
// BOARD REPRESENTATION: 0x88. Squares are 0..127; a square is on the real board
// iff (sq & 0x88) == 0. This makes off-board detection a single AND — no row/col
// bounds checks in the move-generation inner loops — which is the whole reason
// the 0x88 trick exists. file = sq & 7, rank = sq >> 4 (rank 0 = white's 1st rank,
// file 0 = the a-file).
#ifndef TYPES_H
#define TYPES_H

#include <cstdint>
#include <string>

// Piece types (unsigned magnitude). 0 = empty square.
enum PieceType { PAWN = 1, KNIGHT = 2, BISHOP = 3, ROOK = 4, QUEEN = 5, KING = 6 };

// Pieces are stored signed on the board: white = +type, black = -type, 0 = empty.
inline int  pieceColor(int p) { return (p > 0) - (p < 0); }   // +1 / -1 / 0
inline int  pieceType(int p)  { return p < 0 ? -p : p; }

constexpr int WHITE = +1;
constexpr int BLACK = -1;

// Castling-rights bitmask.
enum Castle { C_WK = 1, C_WQ = 2, C_BK = 4, C_BQ = 8 };

// ---- 0x88 square helpers ----------------------------------------------------
inline int  fileOf(int sq) { return sq & 7; }
inline int  rankOf(int sq) { return sq >> 4; }
inline int  makeSq(int file, int rank) { return rank * 16 + file; }
inline bool onBoard(int sq) { return (sq & 0x88) == 0; }

// Convert a square to algebraic text (e.g. 4 -> "e1"); "-" if off-board.
inline std::string sqToStr(int sq) {
    if (!onBoard(sq)) return "-";
    return std::string(1, char('a' + fileOf(sq))) + char('1' + rankOf(sq));
}

// A move. `captured` is filled in at generation time so move ordering and the
// quiescence search can see captures without re-reading the board.
struct Move {
    int  from = 0;
    int  to   = 0;
    int  promo = 0;            // promotion piece type (KNIGHT..QUEEN) or 0
    int  captured = 0;         // signed captured piece (0 if none); the pawn for e.p.
    bool isEnPassant = false;
    bool isCastle    = false;
    bool isDoublePush= false;

    bool isCapture() const { return captured != 0 || isEnPassant; }

    // Long algebraic / UCI form: "e2e4", "e7e8q".
    std::string uci() const {
        std::string s = sqToStr(from) + sqToStr(to);
        if (promo) {
            const char c = promo == KNIGHT ? 'n' : promo == BISHOP ? 'b'
                         : promo == ROOK   ? 'r' : 'q';
            s += c;
        }
        return s;
    }
    bool operator==(const Move& m) const {
        return from == m.from && to == m.to && promo == m.promo;
    }
};

#endif // TYPES_H
