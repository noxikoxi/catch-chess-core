# ♟️ catch-chess-core

Shared **C++23** chess foundation library developed as part of the Master's thesis *"Implementation and Comparative Analysis of Chess Algorithms"*. It provides board representation, move generation, Zobrist hashing, the UCI protocol, Perft/bench tooling, and an interactive terminal UI (FTXUI).

This repository intentionally contains **no search or evaluation logic**. Instead, it exposes the `engine_core` and `tui` Bazel libraries consumed by the engines built on top of it.

---

## 🧭 Project Ecosystem

This project is split into three independent repositories:

| Repository | Role |
|---|---|
| **[`catch-chess-core`](https://github.com/noxikoxi/catch-chess-core)** *(this repo)* | Shared C++23 core: bitboards, move generation, hashing, UCI, Perft, bench, FTXUI terminal UI. |
| **[`catch-mate`](https://github.com/noxikoxi/catch-mate)** | Classical alpha-beta chess engine (Negamax + PVS, Lazy SMP, PeSTO-based eval, pondering; ~2283+ Elo). |
| **[`catch-path`](https://github.com/noxikoxi/catch-path)** | AlphaZero-style MCTS + residual CNN engine (LibTorch) with a Python training pipeline. |

---

## ✨ Features

- **Bitboard representation** with compile-time selection between **PEXT** (x86_64 BMI2) and **magic bitboards** (used automatically on Apple Silicon and non-BMI2 targets).
- **Legal move generation** with make/unmake, incremental **Zobrist hashing**, and a separate **pawn-only hash**.
- **UCI protocol handler** (`UCIHandler`) running searches on a background thread with support for `Hash`, `Threads`, `Ponder` (`go ponder` / `ponderhit`), `MultiPV`, `Move Overhead`, `go depth`/`movetime`/clock controls, and deterministic `bench`.
- **Interactive Terminal UI** (`src/tui/`, powered by [FTXUI](https://github.com/ArthurSonzogni/FTXUI)) shared by engines via `--tui`.
- **Perft suite** for verifying move-generator accuracy and speed.

---

## 🛠 System Requirements

### Bazel
The project requires **Bazel `8.5.1`** (pinned in `.bazelversion`). Using [Bazelisk](https://github.com/bazelbuild/bazelisk) is recommended so the right version is downloaded automatically:

```bash
# macOS
brew install bazelisk

# Linux / macOS (via npm)
npm install -g @bazel/bazelisk
```

### Compiler & Platform Notes
- **macOS (Apple Silicon):** `.bazelrc` expects Homebrew LLVM (`brew install llvm`) and targets Apple Silicon (`-mcpu=apple-m1`). To build with Apple's system Clang instead, pass `--repo_env=CC=/usr/bin/clang`.
- **Linux (x86_64):** Clang (`CC=clang`) on a CPU supporting `BMI2` and `POPCNT` (`-mbmi2 -mpopcnt`).
- **Windows:** Clang-cl / MSVC — run Bazel inside **Developer PowerShell for VS** so compiler and linker paths are configured.

---

## 🏗️ Project Structure

- **`//src:engine_core`** (`cc_library`): Board, bitboards, move generation, Zobrist hashing, UCI handler, bench.
- **`//src/tui:tui`** (`cc_library`): Reusable FTXUI terminal interface for playing against any engine wired to `engine_core`.
- **`//src:chess_core`** (`cc_binary`): Lightweight diagnostic binary that runs a compiler check and Perft benchmarks (does not play chess).

---

## 🚀 Building & Running

```bash
git clone https://github.com/noxikoxi/catch-chess-core.git
cd catch-chess-core

# Build the core library
bazel build //src:engine_core

# Build and run the Perft diagnostic tool
bazel run --config=release //src:chess_core
```

---

## 🧪 Testing

```bash
# Run all unit tests
bazel test //...

# Run individual test suites
bazel test //tests:board //tests:bitboard //tests:uci //tests:bench
bazel test --config=perft //tests:perft
```

---

## 📄 License

Licensed under the [MIT License](LICENSE).

---

## 🔗 Useful Links

- [Bazel Documentation](https://bazel.build/docs)
- [Bazelisk — Bazel version manager](https://github.com/bazelbuild/bazelisk)
- [UCI Protocol Specification](https://www.chessprogramming.org/UCI)
