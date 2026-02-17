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
| **v0.3**   | Principal variation search, reverse futility pruning.                |
| **v0.4**   | Static exchange evaluation, counter moves history.                   |
| **v1.0**   | Final version, improved evaluation function.                         |


## 🚀 Version-to-Version Progress (Startpos)
| Version    | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**   | 10.02.26 |    10     |    10    |    346M     | 3.65M |   b1c3    |
| **v0.2**   | 10.02.26 |    11     |    37    |    751M     | 7.9M  |   e2e4    |
| **v0.2.1** | 10.02.26 |    13     |    41    |    681M     | 7.17M |   e2e4    |
| **v0.3**   | 11.02.26 |    14     |    44    |    641M     | 6.75M |   e2e4    |
| **v0.4**   | 11.02.26 |    20     |    38    |    390M     | 4.1M  |   e2e4    |
| **v1.0**   | 17.02.26 |    18     |    36    |    271M     | 2.86M |   e2e4    |
---

## 🚀 Version-to-Version Progress (Kiwiete)
| Version    | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**   | 10.02.26 |     8     |    8     |    373M     | 3.9M  |   e2xa6   |
| **v0.2**   | 10.02.26 |     7     |    38    |   831.4M    | 8.75M |   e2xa6   |
| **v0.2.1** | 10.02.26 |    10     |    41    |    806M     | 8.5M  |   e2xa6   |
| **v0.3**   | 11.02.26 |    10     |    39    |    770M     | 8.1M  |   e2xa6   |
| **v0.4**   | 11.02.26 |    18     |    34    |   437.5M    | 4.6M  |   e2xa6   |
| **v1.0**   | 17.02.26 |    17     |    33    |    316M     | 3.33M |   d5xe6   |
---

## 🚀 Version-to-Version Progress (Middlegame)
| Version    | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**   | 10.02.26 |     9     |    9     |   288.5M    | 3.03M |   d2d4    |
| **v0.2**   | 10.02.26 |     7     |    38    |   862.5M    | 9.07M |   c4c5    |
| **v0.2.1** | 10.02.26 |    10     |    39    |    894M     | 9.4M  |   c4c5    |
| **v0.3**   | 11.02.26 |    11     |    39    |   824.3M    | 8.7M  |   c4c5    |
| **v0.4**   | 11.02.26 |    20     |    36    |   476.5M    |  5M   |   c4c5    |
| **v1.0**   | 17.02.26 |    19     |    34    |    328M     | 3.5M  |   c4c5    |
---

## 🚀 Version-to-Version Progress (Pawn Endgame)
| Version    | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:-----------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**   | 10.02.26 |    11     |    11    |   489.4M    | 5.15M |   g2xh3   |
| **v0.2**   | 10.02.26 |    10     |    28    |    976M     | 10.3M |   g2xh3   |
| **v0.2.1** | 10.02.26 |    13     |    30    |    923M     | 9.7M  |   g2xh3   |
| **v0.3**   | 11.02.26 |    13     |    30    |    750M     | 7.9M  |   g2xh3   |
| **v0.4**   | 11.02.26 |    24     |    32    |    550M     | 5.8M  |   g2xh3   |
| **v1.0**   | 17.02.26 |    23     |    31    |    438M     | 4.6M  |   g2xh3   |
---

DUMMY DATA
## 📊 Strength Measurement (Self-Play Matches)
| Matchup       |  Score  | Games | $\Delta Elo$ | Status                             |
|:--------------|:-------:|:-----:|:------------:|:-----------------------------------|
| v0.3 vs v0.2  | 75 - 25 |  100  |     +191     | Massive gain from LMR/NMP.         |
| v0.3 vs v0.3a | 52 - 48 |  100  |     +14      | Small tuning, within error margin. |

