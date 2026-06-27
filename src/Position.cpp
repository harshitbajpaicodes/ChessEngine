#include "Position.h"

#include <cctype>
#include <sstream>

namespace {

// Direction offsets in 0x88 space.
const int KNIGHT_DIRS[8] = { 31, 33, 14, 18, -31, -33, -14, -18 };
const int KING_DIRS[8]   = { 16, -16, 1, -1, 15, 17, -15, -17 };
const int BISHOP_DIRS[4] = { 15, 17, -15, -17 };
const int ROOK_DIRS[4]   = { 16, -16, 1, -1 };

// Per-square mask AND-ed into castling rights whenever a piece leaves or lands on
// the square. e.g. the king leaving e1 clears both white rights; a rook leaving
// (or being captured on) a1 clears white queenside. Initialised in build().
struct CastleMaskInit {
    int mask[128];
    CastleMaskInit() {
        for (int i = 0; i < 128; ++i) mask[i] = 0xF;          // default: change nothing
        mask[makeSq(4, 0)] = ~(C_WK | C_WQ) & 0xF;            // e1
        mask[makeSq(0, 0)] = ~C_WQ & 0xF;                     // a1
        mask[makeSq(7, 0)] = ~C_WK & 0xF;                     // h1
        mask[makeSq(4, 7)] = ~(C_BK | C_BQ) & 0xF;            // e8
        mask[makeSq(0, 7)] = ~C_BQ & 0xF;                     // a8
        mask[makeSq(7, 7)] = ~C_BK & 0xF;                     // h8
    }
};
const CastleMaskInit CASTLE_MASK;

int charToPiece(char c) {
    int sign = std::isupper(static_cast<unsigned char>(c)) ? WHITE : BLACK;
    switch (std::tolower(static_cast<unsigned char>(c))) {
        case 'p': return sign * PAWN;
        case 'n': return sign * KNIGHT;
        case 'b': return sign * BISHOP;
        case 'r': return sign * ROOK;
        case 'q': return sign * QUEEN;
        case 'k': return sign * KING;
    }
    return 0;
}

char pieceToChar(int p) {
    const char* sym = ".PNBRQK";
    char c = sym[pieceType(p)];
    return p < 0 ? char(std::tolower(static_cast<unsigned char>(c))) : c;
}

} // namespace

bool Position::setFromFEN(const std::string& fen) {
    for (int i = 0; i < 128; ++i) board[i] = 0;
    side = WHITE; castling = 0; ep = -1; halfmove = 0; fullmove = 1;

    std::istringstream ss(fen);
    std::string boardPart, sidePart, castlePart, epPart;
    if (!(ss >> boardPart >> sidePart >> castlePart >> epPart)) return false;
    ss >> halfmove >> fullmove;                  // optional; ignored if absent

    // FEN lists rank 8 first, down to rank 1.
    int rank = 7, file = 0;
    for (char c : boardPart) {
        if (c == '/') { --rank; file = 0; }
        else if (std::isdigit(static_cast<unsigned char>(c))) { file += c - '0'; }
        else {
            if (rank < 0 || file > 7) return false;
            board[makeSq(file, rank)] = static_cast<signed char>(charToPiece(c));
            ++file;
        }
    }

    side = (sidePart == "w") ? WHITE : BLACK;
    for (char c : castlePart) {
        if (c == 'K') castling |= C_WK;
        else if (c == 'Q') castling |= C_WQ;
        else if (c == 'k') castling |= C_BK;
        else if (c == 'q') castling |= C_BQ;
    }
    if (epPart != "-" && epPart.size() == 2)
        ep = makeSq(epPart[0] - 'a', epPart[1] - '1');
    return true;
}

int Position::kingSquare(int color) const {
    const int king = color * KING;
    for (int sq = 0; sq < 128; ++sq)
        if (onBoard(sq) && board[sq] == king) return sq;
    return -1;
}

// Is `sq` attacked by color `bySide`? Checks every attacker geometry.
bool Position::isAttacked(int sq, int bySide) const {
    // Pawns: a pawn of `bySide` attacks `sq` from the two squares diagonally
    // "behind" `sq` relative to that pawn's marching direction.
    const int pawn = bySide * PAWN;
    const int back = bySide == WHITE ? -16 : 16;   // step from sq toward the attacker
    for (int d : { back - 1, back + 1 }) {
        const int s = sq + d;
        if (onBoard(s) && board[s] == pawn) return true;
    }
    // Knights.
    const int knight = bySide * KNIGHT;
    for (int d : KNIGHT_DIRS) {
        const int s = sq + d;
        if (onBoard(s) && board[s] == knight) return true;
    }
    // King (for adjacency / castling-through-check tests).
    const int king = bySide * KING;
    for (int d : KING_DIRS) {
        const int s = sq + d;
        if (onBoard(s) && board[s] == king) return true;
    }
    // Sliding pieces: walk each ray until a piece is hit.
    const int bishop = bySide * BISHOP, queen = bySide * QUEEN, rook = bySide * ROOK;
    for (int d : BISHOP_DIRS) {
        for (int s = sq + d; onBoard(s); s += d) {
            if (board[s] == 0) continue;
            if (board[s] == bishop || board[s] == queen) return true;
            break;                                 // any other piece blocks the ray
        }
    }
    for (int d : ROOK_DIRS) {
        for (int s = sq + d; onBoard(s); s += d) {
            if (board[s] == 0) continue;
            if (board[s] == rook || board[s] == queen) return true;
            break;
        }
    }
    return false;
}

void Position::makeMove(const Move& m) {
    const int us = side;
    const int moving = board[m.from];
    const bool resetClock = (pieceType(moving) == PAWN) || m.isCapture();

    ep = -1;                                      // cleared unless this is a double push

    // Move the piece.
    board[m.to]   = board[m.from];
    board[m.from] = 0;

    // En-passant capture removes the pawn that sits beside the destination.
    if (m.isEnPassant)
        board[m.to + (us == WHITE ? -16 : 16)] = 0;

    // Promotion replaces the pawn on the last rank.
    if (m.promo)
        board[m.to] = static_cast<signed char>(us * m.promo);

    // Double push exposes an en-passant target.
    if (m.isDoublePush)
        ep = m.from + (us == WHITE ? 16 : -16);

    // Castling also moves the rook.
    if (m.isCastle) {
        const int rank = rankOf(m.from);
        if (fileOf(m.to) == 6) {                  // king-side: rook h->f
            board[makeSq(5, rank)] = board[makeSq(7, rank)];
            board[makeSq(7, rank)] = 0;
        } else {                                  // queen-side: rook a->d
            board[makeSq(3, rank)] = board[makeSq(0, rank)];
            board[makeSq(0, rank)] = 0;
        }
    }

    // Update castling rights from the squares touched.
    castling &= CASTLE_MASK.mask[m.from] & CASTLE_MASK.mask[m.to];

    halfmove = resetClock ? 0 : halfmove + 1;
    if (us == BLACK) ++fullmove;
    side = -side;
}

std::string Position::toString() const {
    std::ostringstream os;
    for (int rank = 7; rank >= 0; --rank) {
        os << (rank + 1) << "  ";
        for (int file = 0; file < 8; ++file)
            os << pieceToChar(board[makeSq(file, rank)]) << ' ';
        os << '\n';
    }
    os << "   a b c d e f g h\n";
    os << (side == WHITE ? "White" : "Black") << " to move";
    if (ep >= 0) os << "   ep=" << sqToStr(ep);
    os << "   castling=";
    if (!castling) {
        os << '-';
    } else {
        if (castling & C_WK) os << 'K';
        if (castling & C_WQ) os << 'Q';
        if (castling & C_BK) os << 'k';
        if (castling & C_BQ) os << 'q';
    }
    return os.str();
}
