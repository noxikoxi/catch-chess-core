# ♟️ Chess Engine & Master's Thesis Progress

## 📅 Minimax Project State

| Feature                      | Engine (Code) | Thesis (Text) | Description / Notes                      |
|:-----------------------------|:-------------:|:-------------:|:-----------------------------------------|
| **Bitboards Representation** |       ✅       |       ✅       | Board state, piece attacks, occupancy.   |
| **Move Generation**          |       ✅       |       ✅       | Pseudo-legal, legal moves, Perft-tested. |
| **Negamax Search**           |       ✅       |       ✅       | Core search algorithm.                   |
| **UCI Integration**          |       ✅       |       ✅       | Communication protocol for chess GUIs.   |
| **Opening Book**             |       ❌       |       ❌       | Opening book with many variants.         |
| **Endgame Tablebases**       |       ❌       |       ❌       | Tables for endgames positions.           |
| **MCTS Engine**              |      🛠️      |       ❌       | MCTS version of chess engine.            |


## 🧠 MCTS Engine Project State
| Feature                                                | Engine (Code) | Thesis (Text) |
|:-------------------------------------------------------|:-------------:|:-------------:|
| **Core NN Architecture**                               |       ✅       |       ❌       |
| **Dataset Preparation**                                |       ✅       |       ❌       |
| **Core MCTS**                                          |       ✅       |       ❌       |
| **Cache for NN calls**                                 |      ️✅       |       ❌       |
| **Batching for NN calls**                              |       ✅       |       ❌       |
| **Tree reuse**                                         |       ✅       |       ❌       |
| **Illegal move masking**                               |       ❌       |       ❌       |
| **Fix gradient clipping order**                        |       ✅       |       ❌       |
| **BF16 / remove GradScaler**                           |       ✅       |       ❌       |
| **Input encoding fixes (norm + flip + 2x rep planes)** |       ❌       |       ❌       |
| **SE blocks (ResBlock upgrade)**                       |       ❌       |       ❌       |
| **WDL value head**                                     |       ❌       |       ❌       |
| **Moves-left head**                                    |       ❌       |       ❌       |
| **Plane-based move encoding**                          |       ❌       |       ❌       |
| **Repetition planes in input**                         |       ❌       |       ❌       |
| **Dirichlet noise at root**                            |       ❌       |       ❌       |
| **Draw detection (repetition)**                        |       ❌       |       ❌       |
| **Dataset: filter opening moves (<10)**                |       ❌       |       ❌       |
| **Dataset: filter game length (20-80 moves)**          |       ❌       |       ❌       |
| **Dataset: verify value label distribution**           |       ❌       |       ❌       |
| **Self-play data generation pipeline**                 |       ❌       |       ❌       |
| **Self-play game generation loop**                     |       ❌       |       ❌       |
| **Evaluation gate (new vs best, 55% thresh)**          |       ❌       |       ❌       |

### Deferred (post-thesis / future work)
- Multithreaded search + virtual loss
- TensorRT / ONNX export
- Syzygy tablebase integration

### Value label strategy (pick one)
- ✅ Game outcome + filtering — current, honest, improve with length/opening filters
- ✅ Self-play — ideal long term, fully original

## ⚡ Search & Performance Optimizations
| Optimization                   | Engine (Code) | Thesis (Text) |
|:-------------------------------|:-------------:|:-------------:|
| **Alpha-Beta Search**          |       ✅       |       ✅       |
| **Zobrist Hashing**            |       ✅       |       ✅       |
| **Move Ordering + ID**         |       ✅       |       ✅       |
| **Killer Moves**               |       ✅       |       ✅       |
| **Moves History**              |       ✅       |       ✅       |
| **MVV-LVA Captures**           |       ✅       |       ✅       |
| **Quiescence Search**          |       ✅       |       ✅       |
| **Transposition Table**        |       ✅       |       ✅       |
| **Null Move Pruning**          |       ✅       |       ✅       |
| **Late Move Reduction**        |       ✅       |       ✅       |
| **Aspiration Windows**         |       ✅       |       ✅       |
| **Mate Search logic**          |       ✅       |      $-$      |
| **Time Management**            |       ✅       |      $-$      |
| **Principal Variation Search** |       ✅       |       ✅       |
| **Reverse Futurity Pruning**   |       ✅       |       ✅       |
| **Static Evaluation Change**   |       ✅       |       ✅       |
| **Counter Moves**              |       ✅       |       ✅       |
---

## 🧠 Evaluation Function
| Evaluation Component    | Engine (Code) | Thesis (Text) | Notes                                                                                        |
|:------------------------|:-------------:|:-------------:|:---------------------------------------------------------------------------------------------|
| **Material Balance**    |       ✅       |       ✅       | Base piece values (e.g., P=100, N=320).                                                      |
| **Piece-Square Tables** |       ✅       |       ✅       | Position-based bonuses for all pieces.                                                       |
| **PeSTO Tables**        |       ✅       |       ✅       | Position-based values for pieces, bonuses for all pieces. Calculated from millions of games. |
| **Mobility**            |       ✅       |       ✅       | Rewarding piece activity (number of safe moves).                                             |
| **King Safety**         |       ✅       |       ✅       | Pawn shield, pawn storm, king's attackers.                                                   |
| **Single Pawn**         |       ✅       |       ✅       | Doubled, isolated, and passed pawns.                                                         |
| **Pawn Groups**         |       ✅       |       ✅       | Pawn chain, islands, duo pawns.                                                              |
| **Pawn Hash Tables**    |       ✅       |      $-$      | Tables with pawn structure hash.                                                             |
| **Tapered Evaluation**  |       ✅       |       ✅       | Interpolating MG/EG values for smooth transitions.                                           |

---

## 📡 UCI Protocol Implementation
| Command          | Supported Options / Arguments                                      | Status | Description                                  |
|:-----------------|:-------------------------------------------------------------------|:------:|:---------------------------------------------|
| **`uci`**        | —                                                                  |   ✅    | Identifies engine and responds with `uciok`. |
| **`isready`**    | —                                                                  |   ✅    | Sync check, responds with `readyok`.         |
| **`ucinewgame`** | —                                                                  |   ✅    | Clears Transposition Table and History.      |
| **`position`**   | `startpos`, `fen [str]`, `moves [list]`                            |   ✅    | Sets up the board and plays move sequences.  |
| **`go`**         | `wtime`, `btime`, `winc`, `binc`, `depth`, `movestogo`, `movetime` |   ✅    | Starts search with time/depth limits.        |
| **`stop`**       | —                                                                  |   ✅    | Interrupts current search.                   |
| **`quit`**       | —                                                                  |   ✅    | Exits the application.                       |
| **`option`**     | `Hash`                                                             |   ✅    | Sets Hash size for transposition table.      |

---

## ⏱️ Time Management Logic
| Feature          |  Implementation  | Description                                       |
|:-----------------|:----------------:|:--------------------------------------------------|
| **Fixed Time**   |    `movetime`    | Search finishes exactly after the specified time. |
| **Fixed Depth**  |     `depth`      | Search goes up to the specified ply limit.        |
| **Classic Time** |   `movestogo`    | `Time / (moves_to_go + 1)` calculation.           |
| **Infinite/Inc** | `wtime` / `winc` | `Time / 40 + (Increment * 0.7)` heuristic.        |
