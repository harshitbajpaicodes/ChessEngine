// Eval.h — static evaluation of a position.
#ifndef EVAL_H
#define EVAL_H

#include "Position.h"

// Score in centipawns, ALWAYS from the side-to-move's point of view (positive =
// the player to move is better). Returning it relative to the mover is what lets
// the search use the clean negamax identity  score = -eval(child).
//
// Two terms: material (how much wood each side has) + piece-square tables (where
// the pieces stand — knights like the centre, pawns want to advance, the king
// hides in the middlegame). PSTs give the engine positional sense beyond counting.
int evaluate(const Position& pos);

#endif // EVAL_H
