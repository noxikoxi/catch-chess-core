# 📈 Chess Engine Evaluation & Benchmarking Journal

## 🖥️ Test Environment
* **CPU:** AMD Ryzen 5 5600X
* **RAM:** 32GB DDR4
* **OS:** Manjaro Linux, kernel Linux 6.12.68-1-MANJARO
* **Compiler:** Clang 21.1.6

---

## 🚀 Version specification
| Version    | Key Changes                                                          |
|:-----------|:---------------------------------------------------------------------|
| **v0.0**   | Move generation + perft.                                             |
| **v0.1**   | The first stable release of the engine. <br/>Negamax, ID and TT.     |
| **v0.2**   | Time managements improvements. Quiescence search, null move pruning. |
| **v0.2.1** | Late move reduction, aspiration window, scoring in moves to mate.    |


## 🚀 Version-to-Version Progress (Startpos)
| Version    | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**   | -        |     -     |    -     |      -      |   -   |     -     |
| **v0.2**   | -        |     -     |    -     |      -      |   -   |     -     |
| **v0.2.1** | 10.02.26 |    13     |    33    |    681M     | 7.17M |   e2e4    |
---

## 🚀 Version-to-Version Progress (Kiwiete)
| Version    | Date     | Max Depth | Seldepth | Total Nodes | NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:----:|:---------:|
| **v0.1**   | -        |     -     |    -     |      -      |  -   |     -     |
| **v0.2**   | -        |     -     |    -     |      -      |  -   |     -     |
| **v0.2.1** | 10.02.26 |    10     |    39    |    806M     | 8.5M |   e2xa6   |
---

## 🚀 Version-to-Version Progress (Middlegame)
| Version    | Date     | Max Depth | Seldepth | Total Nodes | NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:----:|:---------:|
| **v0.1**   | -        |     -     |    -     |      -      |  -   |     -     |
| **v0.2**   | -        |     -     |    -     |      -      |  -   |     -     |
| **v0.2.1** | 10.02.26 |    10     |    36    |    894M     | 9.4M |   c4c5    |
---

## 🚀 Version-to-Version Progress (Pawn Endgame)
| Version    | Date     | Max Depth | Seldepth | Total Nodes | NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:----:|:---------:|
| **v0.1**   | -        |     -     |    -     |      -      |  -   |     -     |
| **v0.2**   | -        |     -     |    -     |      -      |  -   |     -     |
| **v0.2.1** | 10.02.26 |    13     |    26    |    923M     | 9.7M |   g2xh3   |
---

DUMMY DATA
## 📊 Strength Measurement (Self-Play Matches)
| Matchup       |  Score  | Games | $\Delta Elo$ | Status                             |
|:--------------|:-------:|:-----:|:------------:|:-----------------------------------|
| v0.3 vs v0.2  | 75 - 25 |  100  |     +191     | Massive gain from LMR/NMP.         |
| v0.3 vs v0.3a | 52 - 48 |  100  |     +14      | Small tuning, within error margin. |

