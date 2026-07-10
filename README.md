# ♟️ ChessEngine — Core

This repository contains the foundational mechanics for the ChessEngine project (developed as part of a Master's thesis). It is designed as a standalone, shared C++ library that handles board representation, move generation, the UCI protocol, and performance testing (Perft).

It does not contain search or evaluation algorithms (like Minimax or MCTS) itself. Instead, it provides the `engine_core` library intended to be linked into those specific engine implementations.

---

## 🛠 System Requirements

### Bazel
The project strictly requires **Bazel version `8.5.1`** (defined in `.bazelversion`). Using [Bazelisk](https://github.com/bazelbuild/bazelisk) is highly recommended as it will automatically fetch and use the correct version.

```bash
# Linux / macOS (via npm)
npm install -g @bazel/bazelisk

# Or download the binary directly
curl -Lo bazelisk https://github.com/bazelbuild/bazelisk/releases/latest/download/bazelisk-linux-amd64
chmod +x bazelisk
sudo mv bazelisk /usr/local/bin/bazel
```

> **Windows Note:** To avoid manual path configuration, run Bazel commands inside the **Developer PowerShell for VS**. This ensures all MSVC compiler and linker paths are properly loaded.

### Compiler
- **Linux / macOS:** Clang (configured automatically via `.bazelrc`).
- **Windows:** Clang-cl / MSVC.

---

## 🏗️ Project Structure

The build configuration separates the core logic from the executable:
- **`engine_core` (cc_library):** Contains all headers and implementations (board, move generation, UCI parser, etc.). Excludes `main.cpp` and `perft.cpp`.
- **`chess_core` (cc_binary):** A lightweight diagnostic executable that links against `engine_core` and `perft`. It is used to verify compiler configurations and run Perft benchmarks.

---

## 🚀 Building & Running

### Build the Core Library
To compile the core library (useful to ensure everything compiles before linking to other engines):
```bash
bazel build //src:engine_core
```

### Build and Run the Diagnostic Tool
The main binary does not play chess. It runs a compiler check and executes a Perft (Performance Test) to validate the speed and accuracy of the move generator.

```bash
bazel run --config=release //src:chess_core
```
*(Note: Compiling with `--config=release` is strongly recommended for Perft, as compiler optimizations significantly impact move generation speed).*

---

## 🧪 Testing

The core mechanics are strictly tested to ensure there are no illegal moves or hashing collisions.

```bash
# Run board mechanics and hashing tests
bazel test //tests:board

# Run bitboard utility tests
bazel test //tests:bitboard
```

---

## 🔗 Useful Links

- [Bazel Documentation](https://bazel.build/docs)
- [Bazelisk — Bazel version manager](https://github.com/bazelbuild/bazelisk)
- [UCI Protocol Specification](https://www.chessprogramming.org/UCI)