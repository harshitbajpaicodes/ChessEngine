// MoveGen.h — move generation.
#ifndef MOVEGEN_H
#define MOVEGEN_H

#include <vector>
#include "Position.h"

// Pseudo-legal moves: all moves that obey piece movement rules but may leave the
// mover's own king in check.
std::vector<Move> generatePseudoLegal(const Position& pos);

// Fully legal moves: pseudo-legal moves filtered so the mover is never left in
// check. Strategy = generate pseudo-legal, COPY-MAKE each, keep it only if the
// mover's king is safe afterwards. Simple and provably correct (validated by
// perft); pins and discovered checks fall out for free without special-casing.
std::vector<Move> generateLegal(const Position& pos);

#endif // MOVEGEN_H
