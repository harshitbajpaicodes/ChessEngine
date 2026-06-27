// Position.h — full board state, FEN I/O, move application, attack detection.
#ifndef POSITION_H
#define POSITION_H

#include <string>
#include "Types.h"

// One complete chess position. Small and trivially copyable on purpose: the
// search and perft use COPY-MAKE (copy the position, apply the move to the copy)
// rather than make/unmake. Copy-make removes a whole class of "unmake forgot to
// restore X" bugs — the original is never mutated — and an 0x88 board is only
// 128 signed bytes, so copying is cheap.
struct Position {
    signed char board[128] = {0};   // 0x88; signed piece codes, 0 = empty
    int side     = WHITE;           // side to move
    int castling = 0;               // C_WK | C_WQ | C_BK | C_BQ
    int ep       = -1;              // en-passant target square, or -1
    int halfmove = 0;               // halfmove clock (50-move rule)
    int fullmove = 1;

    // Set up from a FEN string. Returns false on a malformed FEN.
    bool setFromFEN(const std::string& fen);

    // The standard starting position.
    void setStart() { setFromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); }

    // Apply a (legal or pseudo-legal) move to THIS position in place.
    void makeMove(const Move& m);

    // Square of the given side's king (assumes one exists).
    int kingSquare(int color) const;

    // Is `sq` attacked by any piece of color `bySide`? Backs check detection and
    // castling legality.
    bool isAttacked(int sq, int bySide) const;

    // Is `color`'s king currently in check?
    bool inCheck(int color) const { return isAttacked(kingSquare(color), -color); }

    // Pretty ASCII board (rank 8 at top) plus side/castling/ep line.
    std::string toString() const;
};

#endif // POSITION_H
