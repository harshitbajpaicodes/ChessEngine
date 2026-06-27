# Chess Engine

A complete chess engine in modular C++17: fully **legal move generation**,
**minimax** search, **alpha-beta pruning**, and a material + piece-square
**evaluation function**. Plays a legal, sensible game and finds forced mates.

> The move generator is **proven correct by `perft`** — its leaf-node counts match
> the published reference values on the start position, "Kiwipete," and four other
> standard test positions that specifically stress en passant, promotions,
> castling, pins, and discovered checks. Alpha-beta returns the **identical** score
> to plain minimax while searching ~30× fewer nodes.

---

## 1. Features (and where each lives)

| Feature | Where | Notes |
|---|---|---|
| **Legal move generation** | `MoveGen.cpp` | pseudo-legal generation + copy-make legality filter; castling, en passant, promotion, pins, check evasion all handled |
| **Minimax** | `Search::minimax` | plain negamax, no pruning — kept separate so pruning's effect is measurable |
| **Alpha-beta pruning** | `Search::alphaBeta*` | same result as minimax, far fewer nodes; MVV-LVA move ordering makes the cutoffs bite |
| **Evaluation function** | `Eval.cpp` | material values + piece-square tables, scored from the side-to-move's view (negamax-ready) |
| *(bonus)* quiescence search | `Search::quiesce` | resolves pending captures at the leaves to avoid the horizon effect |

---

## 2. Build & run

```sh
g++ -std=c++17 -O2 -o chess src/*.cpp        # or: cmake -S . -B build && cmake --build build
```
```sh
./chess demo                 # scripted demonstration of all four features
./chess perft 5              # legal-move leaf counts from the start position
./chess bestmove 5           # best move + evaluation for the start position
./chess compare 4            # minimax vs alpha-beta node counts (pruning win)
./chess selfplay 4 20        # engine plays itself for 20 plies
./chess play 4               # play against it (you are White): type moves like e2e4
./chess bestmove 6 "6k1/5ppp/8/8/8/8/8/R6K w - - 0 1"   # any FEN as an argument
```

---

## 3. DSA skills demonstrated

### Trees / game-tree search
Minimax explores the game tree: each node is a position, each edge a move, and the
value of a node is the best the side to move can force. The engine alternates
maximising/minimising — expressed in the cleaner **negamax** form
`value(node) = max over moves of −value(child)`, which is mathematically identical
to minimax for a zero-sum game.

### Greedy + branch-and-bound (alpha-beta)
**Alpha-beta pruning** is branch-and-bound on the minimax tree: `alpha` is the best
score the maximiser is already assured, `beta` the best the minimiser is assured;
when `alpha ≥ beta`, the rest of that node's moves cannot affect the result and are
pruned. It returns the *exact same* value as minimax. **Move ordering** (a greedy
heuristic — try captures of valuable pieces by cheap pieces first, "MVV-LVA") makes
the good cutoffs happen early, which is what turns the theoretical speedup into a
real one.

### Algorithm correctness via perft
`perft(depth)` counts the leaf nodes of the legal-move tree. Because a single wrong,
missing, or extra move anywhere changes the count, matching the known references is
strong proof the generator is correct — the standard validation method for chess
engines.

---

## 4. How it works

### Board representation — 0x88
Squares are `0..127`; a square is on-board iff `(sq & 0x88) == 0`. Off-board
detection becomes one bitwise-AND, so the move-generation loops need no row/column
bounds checks. `file = sq & 7`, `rank = sq >> 4`.

### Move generation
`generatePseudoLegal` emits all moves obeying piece geometry (pawns incl.
double-push / en passant / promotion, knights, sliders by ray-walking, king,
castling). `generateLegal` then **copy-makes** each move and keeps it only if the
mover's king is not attacked afterwards. This filter handles pins and discovered
checks for free — no special-case pin detection needed. Castling additionally
checks the king is not in, through, or into check.

### Copy-make (not make/unmake)
A `Position` is ~140 bytes and trivially copyable, so the search copies the
position and applies the move to the copy. This eliminates an entire class of
"unmake forgot to restore X" bugs; the original is never mutated.

### Search
Negamax + alpha-beta, with a **quiescence search** at the leaves that follows only
captures/promotions so the static evaluation is never read in the middle of a
trade. Checkmate is scored `±(MATE − ply)` so the engine prefers faster mates;
stalemate is 0.

### Evaluation
Centipawn material values (P=100, N=320, B=330, R=500, Q=900) plus piece-square
tables that encode positional knowledge (knights toward the centre, pawns advance,
king stays sheltered in the middlegame). Returned from the side-to-move's
perspective for the negamax identity.

---

## 5. Complexity

Let **b** = branching factor (~35 in chess), **d** = search depth.

| | Time | Notes |
|---|---|---|
| Move generation | O(moves) per node | ≤ ~48 pseudo-legal moves typical |
| Legality filter | O(moves) copy-makes | each is an O(64) king-safety scan |
| **Minimax** | **O(bᵈ)** | explores the whole tree |
| **Alpha-beta** | **O(b^(d/2))** best case | with good ordering — i.e. it can search ~**twice as deep** for the same work; ~30× fewer nodes at depth 4 here |
| Evaluation | O(64) per leaf | material + PST scan |

Perft / search are memory-light: O(d) recursion depth × one small `Position` copy
per ply. The natural next steps (not implemented, noted for honesty) are a
transposition table (hash positions to reuse results), iterative deepening with
killer/history move ordering, and bitboards for faster generation.

---

## 6. Layout
```
src/
  Types.h       0x88 squares, piece encoding, Move struct
  Position.*    board state, FEN, makeMove (copy-make), attack/check detection
  MoveGen.*     pseudo-legal generation + legal-move filter
  Eval.*        material + piece-square-table evaluation
  Search.*      minimax, alpha-beta, quiescence, perft, root driver
  main.cpp      CLI: demo / perft / bestmove / compare / selfplay / play
CMakeLists.txt
```
