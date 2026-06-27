# Chess Engine

A modular **C++17** chess engine featuring fully legal move generation, a
minimax search with alpha-beta pruning, and a material plus piece-square
evaluation function. The engine plays a complete legal game, finds forced mates,
and can play against a human or against itself.

The project was designed with correctness, modularity, and verifiable
move-generation accuracy in mind.

---

## Features

* Fully legal move generation, including:

  * Castling (king-side and queen-side)
  * En passant captures
  * Pawn promotion
  * Pins, checks, and check evasion
* Minimax search (negamax form)
* Alpha-beta pruning with MVV-LVA move ordering
* Quiescence search to avoid the horizon effect
* Material + piece-square-table evaluation
* FEN position loading
* Multiple interfaces:

  * Scripted demonstration
  * Perft (move-generation correctness test)
  * Best-move search
  * Minimax vs alpha-beta node comparison
  * Engine self-play
  * Interactive play against the engine

---

## Project Structure

```text
src/
├── Types.h        # 0x88 squares, piece encoding, Move struct
├── Position.h     # Board state interface
├── Position.cpp   # FEN parsing, make-move, attack/check detection
├── MoveGen.h      # Move generation interface
├── MoveGen.cpp    # Pseudo-legal generation + legality filter
├── Eval.h         # Evaluation interface
├── Eval.cpp       # Material + piece-square-table evaluation
├── Search.h       # Search interface
├── Search.cpp     # Minimax, alpha-beta, quiescence, perft
└── main.cpp       # Command-line interface

CMakeLists.txt
```

---

## Building

### Using g++

```bash
g++ -std=c++17 -O2 -o chess src/main.cpp src/Position.cpp src/MoveGen.cpp src/Eval.cpp src/Search.cpp
```

### Using CMake

```bash
cmake -S . -B build
cmake --build build
```

---

## Usage

### Scripted demonstration

```bash
./chess demo
```

### Move-generation correctness test (perft)

```bash
./chess perft 5
```

### Best move for a position

```bash
./chess bestmove 6
./chess bestmove 6 "6k1/5ppp/8/8/8/8/8/R6K w - - 0 1"
```

### Minimax vs alpha-beta comparison

```bash
./chess compare 4
```

### Engine self-play

```bash
./chess selfplay 4 20
```

### Play against the engine (you are White)

```bash
./chess play 4
```

Moves are entered in long algebraic form, for example `e2e4` or `e7e8q` for
promotion.

---

## How It Works

### Board representation

The board uses the **0x88** representation. Squares are numbered `0..127`, and a
square is on the board when `(sq & 0x88) == 0`. Off-board detection becomes a
single bitwise operation, removing the need for explicit row and column bounds
checks inside the move-generation loops.

### Move generation

Pseudo-legal moves are generated for every piece, after which each move is
applied to a copy of the position and kept only if the moving side's king is not
left in check. This **copy-make** strategy keeps the original position untouched
and correctly handles pins and discovered checks without special-case logic.

### Search

The engine searches the game tree using minimax in negamax form, enhanced with
alpha-beta pruning. A quiescence search extends the leaves through captures and
promotions so the static evaluation is never applied in the middle of an exchange.
Checkmates are scored relative to depth so that faster mates are preferred.

### Evaluation

Positions are scored from the side-to-move's perspective using centipawn material
values combined with piece-square tables that reward good piece placement, pawn
advancement, and king safety in the middlegame.

---

## Move-Generation Correctness

Move generation is validated using **perft**, which counts the number of legal
move sequences to a given depth. Because a single missing, extra, or illegal move
changes the count, matching the published reference values is strong evidence of
correctness.

| Position           | Depth | Nodes        | Status |
| ------------------ | ----- | ------------ | ------ |
| Starting position  | 4     | 197,281      | Match  |
| Starting position  | 5     | 4,865,609    | Match  |
| Kiwipete           | 3     | 97,862       | Match  |
| Additional test positions (en passant, promotion, castling edge cases) | — | — | Match |

---

## Algorithm

The search is based on the minimax principle: the value of a position is the best
outcome the side to move can force, assuming optimal play from both sides.

* **Minimax** explores the full game tree to the search depth.
* **Alpha-beta pruning** discards branches that cannot influence the final result,
  returning the exact same value as minimax while examining far fewer nodes.
* **Move ordering** (MVV-LVA) tries the most promising captures first, which makes
  the pruning effective in practice.

In testing, alpha-beta produced the same evaluation as plain minimax while
searching roughly **30x fewer nodes** at depth 4.

---

## Complexity Analysis

Let:

* **b** = branching factor (~35 in chess)
* **d** = search depth

| Operation             | Complexity              |
| --------------------- | ----------------------- |
| Move generation       | **O(moves)** per node   |
| Static evaluation     | **O(64)** per leaf      |
| Minimax search        | **O(bᵈ)**               |
| Alpha-beta (ordered)  | **O(b^(d/2))** best case |

With effective move ordering, alpha-beta approaches its best-case bound, allowing
roughly twice the search depth of plain minimax for the same amount of work.

---

## Validation

The engine has been verified to:

* Match all reference perft counts, including depth 5 from the starting position
  (4,865,609 nodes) and the Kiwipete test position
* Find a forced mate in one
* Produce identical evaluations from minimax and alpha-beta
* Play legal, sensible moves in self-play and interactive modes

---

## Design Decisions

* **0x88 board representation** for branchless off-board detection.
* **Copy-make** instead of make/unmake to eliminate state-restoration bugs.
* **Separate minimax and alpha-beta implementations** so the benefit of pruning
  can be measured directly.
* **Quiescence search** to reduce tactical blunders from the horizon effect.
* **Piece-square tables** for positional understanding beyond raw material.

---

## Limitations

Current implementation:

* Fixed-depth search (no iterative deepening)
* No transposition table
* Mailbox board representation rather than bitboards

Possible future improvements:

* Transposition table with Zobrist hashing
* Iterative deepening with killer and history move ordering
* Bitboard move generation for higher performance
* Opening book and endgame tablebase support

---

## Technologies

* **Language:** C++17
* **Build System:** CMake / g++
* **Core Data Structures:** Game tree, priority-ordered move lists, 0x88 board
* **Algorithms:** Minimax, Alpha-Beta Pruning, Quiescence Search, Perft
