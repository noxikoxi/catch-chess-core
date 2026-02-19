# ♟️ Chess Engine & Master's Thesis Progress

## 📅 General Project State

| Feature                      | Engine (Code) | Thesis (Text) | Description / Notes                      |
|:-----------------------------|:-------------:|:-------------:|:-----------------------------------------|
| **Bitboards Representation** |       ✅       |       ✅       | Board state, piece attacks, occupancy.   |
| **Move Generation**          |       ✅       |       ✅       | Pseudo-legal, legal moves, Perft-tested. |
| **Search**                   |       ✅       |       ✅       | Core search algorithm.                   |
| **UCI Integration**          |       ✅       |       ✅       | Communication protocol for chess GUIs.   |
| **Opening Book**             |       ❌       |       ❌       | Opening book with many variants.         |
| **Endgame Tablebases**       |       ❌       |       ❌       | Tables for endgames positions.           |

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
