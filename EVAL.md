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


DUMMY DATA

## 🚀 Version-to-Version Progress (Startpos)
| Version  | Date     | Max Depth | Total Nodes | Avg. NPS | Best Move |
|:---------|:---------|:---------:|:-----------:|:--------:|:---------:|
| **v0.1** | 01.02.26 |     7     |    1.2M     |   2.1M   |   e2e4    |
| **v0.2** | 05.02.26 |     9     |    4.5M     |   4.8M   |   e2e4    |
| **v0.3** | 10.02.26 |    13     |    21.5M    |   6.1M   |   e2e4    |

---

## 📊 Strength Measurement (Self-Play Matches)
| Matchup       |  Score  | Games | $\Delta Elo$ | Status                             |
|:--------------|:-------:|:-----:|:------------:|:-----------------------------------|
| v0.3 vs v0.2  | 75 - 25 |  100  |     +191     | Massive gain from LMR/NMP.         |
| v0.3 vs v0.3a | 52 - 48 |  100  |     +14      | Small tuning, within error margin. |

