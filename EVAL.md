# 📈 Chess Engine Evaluation & Benchmarking Journal

## 🖥️ Test Environment
* **CPU:** AMD Ryzen 5 5600X
* **RAM:** 32GB DDR4
* **OS:** Manjaro Linux, kernel Linux 6.12.68-1-MANJARO
* **Compiler:** Clang 21.1.6

---

## 🚀 Version specification
| Version         | Key Changes                                                          |
|:----------------|:---------------------------------------------------------------------|
| **v0.0**        | Move generation + perft.                                             |
| **v0.1**        | The first stable release of the engine. <br/>Negamax, ID and TT.     |
| **v0.2**        | Time managements improvements. Quiescence search, null move pruning. |
| **v0.2.1**      | Late move reduction, aspiration window, scoring in moves to mate.    |
| **v0.3**        | Principal variation search, reverse futility pruning.                |
| **v0.4**        | Static exchange evaluation, counter moves history.                   |
| **v1.0**        | Final version, improved evaluation function.                         |
| **mcts v0.1**   | First mcts version, without nn calls cache.                          |
| **mcts v0.1.1** | Cache for nn calls.                                                  |
| **mcts v0.2**   | Batching for nn calls in gpu.                                        |
| **mcts v0.2.1** | Tree Reuse.                                                          |
| **mcts v0.2.2** | BF16.                                                                |
| **mcts v0.2.3** | Float16.                                                             |
| **mcts v0.3**   | SE blocks instead of only residual layers.                           |
| **mcts v0.4**   | Add terminal nodes in mcts.                                          |
| **mcts v0.5**   | Manual Node Pool memory management.                                  |
| **mcts v0.6**   | Spatial moves encoding (changes to about 1M 700K parameters).        |
| **mcts v0.6.1** | LUT table for moves encoding.                                        |
| **mcts v0.7**   | Flip board input encoding.                                           |
| **mcts v0.7.1** | Flip board input encoding with 10M 500K parameters model.            |
| **mcts v0.8**   | Gather mask logic for moves encoding, 1m 700K params.                |


Results of minimax vs mcts (40/180, NULL, 1024MB, UHO_2024_6mvs_+085_+094.pgn):
Elo: 301.33 +/- 229.92, nElo: 429.93 +/- 152.27
LOS: 100.00 %, DrawRatio: 20.00 %, PairsRatio: inf
Games: 20, Wins: 16, Losses: 2, Draws: 2, Points: 17.0 (85.00 %)
Ptnml(0-2): [0, 0, 2, 2, 6], WL/DD Ratio: inf
--------------------------------------------------
Finished match
Total Time: 01:23:47 (hours:minutes:seconds)

Results of minimax vs mcts (40/600, NULL, 1024MB, UHO_2024_6mvs_+085_+094.pgn):
Elo: 133.61 +/- 141.24, nElo: 139.74 +/- 124.33
LOS: 98.62 %, DrawRatio: 20.00 %, PairsRatio: 3.00
Games: 30, Wins: 17, Losses: 6, Draws: 7, Points: 20.5 (68.33 %)
Ptnml(0-2): [1, 2, 3, 3, 6], WL/DD Ratio: 2.00
--------------------------------------------------
Finished match
Total Time: 07:07:31 (hours:minutes:seconds)


## 🚀 Average Stats Benchmark MCTS (BS=16)
| Version             | Seldepth |  Nodes  |  NPS  |
|:--------------------|:--------:|:-------:|:-----:|
| **gpu mcts v0.7**   |    24    | 1024004 | 10777 |
| **gpu mcts v0.7.1** |    26    | 453420  | 4771  |
| **gpu mcts v0.8**   |    30    | 1219272 | 12833 |
---

## 🚀 Average Stats Benchmark MCTS (BS=64)
| Version             | Seldepth |  Nodes  |  NPS  |
|:--------------------|:--------:|:-------:|:-----:|
| **gpu mcts v0.7**   |    24    | 3272016 | 34440 |
| **gpu mcts v0.7.1** |    22    | 1125152 | 11842 |
| **gpu mcts v0.8**   |    28    | 2738368 | 28823 |
---

## 🚀 Average Stats Benchmark MCTS (BS=128)
| Version             | Seldepth |  Nodes  |  NPS  |
|:--------------------|:--------:|:-------:|:-----:|
| **gpu mcts v0.7**   |    18    | 4037600 | 42499 |
| **gpu mcts v0.7.1** |    20    | 1078592 | 11351 |
| **gpu mcts v0.8**   |    23    | 2661760 | 28016 |
---

## 🚀 Average Stats Benchmark MCTS (BS=256)
| Version             | Seldepth |  Nodes  |  NPS  |
|:--------------------|:--------:|:-------:|:-----:|
| **gpu mcts v0.7**   |    19    | 4123392 | 43402 |
| **gpu mcts v0.7.1** |    16    | 1081984 | 11388 |
| **gpu mcts v0.8**   |    20    | 2742720 | 28868 |
---

## 🚀 Average Stats Benchmark MCTS (BS=512)
| Version             | Seldepth |  Nodes  |  NPS  |
|:--------------------|:--------:|:-------:|:-----:|
| **gpu mcts v0.7**   |    13    | 4341888 | 45702 |
| **gpu mcts v0.7.1** |    12    | 1121920 | 11809 |
| **gpu mcts v0.8**   |    15    | 3054848 | 32155 |
---


## 🚀 Version-to-Version Progress (Startpos)
| Version             | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:--------------------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**            | 10.02.26 |    10     |    10    |    346M     | 3.65M |   b1c3    |
| **v0.2**            | 10.02.26 |    11     |    37    |    751M     | 7.9M  |   e2e4    |
| **v0.2.1**          | 10.02.26 |    13     |    41    |    681M     | 7.17M |   e2e4    |
| **v0.3**            | 11.02.26 |    14     |    44    |    641M     | 6.75M |   e2e4    |
| **v0.4**            | 11.02.26 |    20     |    38    |    390M     | 4.1M  |   e2e4    |
| **v1.0**            | 17.02.26 |    18     |    36    |    271M     | 2.86M |   e2e4    |
| **gpu mcts v0.1**   | 07.03.26 |    --     |    45    |     87K     |  918  |   d2d4    |
| **gpu mcts v0.1.1** | 08.03.26 |    --     |    46    |    135K     | 1421  |   d2d4    |
| **gpu mcts v0.2**   | 08.03.26 |    --     |    23    |    1.67M    | 17622 |   d2d4    |
| **gpu mcts v0.2.1** | 08.03.26 |    --     |    23    |    1.7M     | 17946 |   d2d4    |
| **gpu mcts v0.2.2** | 09.03.26 |    --     |    24    |    1.58M    | 16675 |   d2d4    |
| **gpu mcts v0.2.3** | 09.03.26 |    --     |    24    |    1.52M    | 17091 |   d2d4    |
| **gpu mcts v0.3**   | 09.03.26 |    --     |    23    |    1.27M    | 13423 |   c2c4    |
| **gpu mcts v0.4**   | 09.03.26 |    --     |    23    |    1.28M    | 13498 |   c2c4    |
| **gpu mcts v0.5**   | 09.03.26 |    --     |    22    |    1.27M    | 13362 |   c2c4    |
| **gpu mcts v0.6**   | 10.03.26 |    --     |    23    |    1.28M    | 13442 |   g1f3    |
| **gpu mcts v0.6.1** | 10.03.26 |    --     |    23    |    1.3M     | 13681 |   g1f3    |
| **gpu mcts v0.7**   | 10.03.26 |    --     |    23    |    887K     | 9337  |   e2e4    |
| **gpu mcts v0.7.1** | 11.03.26 |    --     |    24    |    401K     | 4226  |   e2e4    |
---

**All gpu mcts test were done on a 12mln pos dataset with nn architecture 128 filters, 6 layers and 50k iterations with cosine lr scheduler and sgd**
~10M 800K Params

from mcts 0.7.1
192 channels with 15 se layers

## 🚀 Version-to-Version Progress (Kiwiete)
| Version             | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:--------------------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**            | 10.02.26 |     8     |    8     |    373M     | 3.9M  |   e2xa6   |
| **v0.2**            | 10.02.26 |     7     |    38    |   831.4M    | 8.75M |   e2xa6   |
| **v0.2.1**          | 10.02.26 |    10     |    41    |    806M     | 8.5M  |   e2xa6   |
| **v0.3**            | 11.02.26 |    10     |    39    |    770M     | 8.1M  |   e2xa6   |
| **v0.4**            | 11.02.26 |    18     |    34    |   437.5M    | 4.6M  |   e2xa6   |
| **v1.0**            | 17.02.26 |    17     |    33    |    316M     | 3.33M |   d5xe6   |
| **gpu mcts v0.1**   | 07.03.26 |    --     |    35    |     85K     |  903  |   e2xa6   |
| **gpu mcts v0.1.1** | 08.03.26 |    --     |    35    |    113K     | 1195  |   e2xa6   |
| **gpu mcts v0.2**   | 08.03.26 |    --     |    43    |    1.37M    | 14425 |   e2xa6   |
| **gpu mcts v0.2.1** | 08.03.26 |    --     |    44    |    1.4M     | 14822 |   e2xa6   |
| **gpu mcts v0.2.2** | 09.03.26 |    --     |    37    |    1.3M     | 13776 |   e2xa6   |
| **gpu mcts v0.2.3** | 09.03.26 |    --     |    37    |    1.32M    | 13986 |   e2xa6   |
| **gpu mcts v0.3**   | 09.03.26 |    --     |    38    |    884K     | 9315  |   e2xa6   |
| **gpu mcts v0.4**   | 09.03.26 |    --     |    38    |    900K     | 9447  |   e2xa6   |
| **gpu mcts v0.5**   | 09.03.26 |    --     |    35    |    887K     | 9337  |   e2xa6   |
| **gpu mcts v0.6**   | 10.03.26 |    --     |    38    |    850K     | 8945  |   e2xa6   |
| **gpu mcts v0.6.1** | 10.03.26 |    --     |    39    |    960K     | 10099 |   e2xa6   |
| **gpu mcts v0.7**   | 10.03.26 |    --     |    23    |    851K     | 8976  |   e2xa6   |
| **gpu mcts v0.7.1** | 11.03.26 |    --     |    30    |    417K     | 4391  |   e2xa6   |
---

## 🚀 Version-to-Version Progress (Middlegame)
| Version             | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:--------------------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**            | 10.02.26 |     9     |    9     |   288.5M    | 3.03M |   d2d4    |
| **v0.2**            | 10.02.26 |     7     |    38    |   862.5M    | 9.07M |   c4c5    |
| **v0.2.1**          | 10.02.26 |    10     |    39    |    894M     | 9.4M  |   c4c5    |
| **v0.3**            | 11.02.26 |    11     |    39    |   824.3M    | 8.7M  |   c4c5    |
| **v0.4**            | 11.02.26 |    20     |    36    |   476.5M    |  5M   |   c4c5    |
| **v1.0**            | 17.02.26 |    19     |    34    |    328M     | 3.5M  |   c4c5    |
| **gpu mcts v0.1**   | 07.03.26 |    --     |    45    |     84K     |  882  |   c4c5    |
| **gpu mcts v0.1.1** | 08.03.26 |    --     |   201    |    717K     | 7548  |   c4c5    |
| **gpu mcts v0.2**   | 08.03.26 |    --     |    37    |    1.43M    | 15098 |   c4c5    |
| **gpu mcts v0.2.1** | 08.03.26 |    --     |    37    |    1.41M    | 14883 |   c4c5    |
| **gpu mcts v0.2.2** | 09.03.26 |    --     |    51    |    1.37M    | 14413 |   c4c5    |
| **gpu mcts v0.2.3** | 09.03.26 |    --     |    37    |    1.32M    | 13986 |   c4c5    |
| **gpu mcts v0.3**   | 09.03.26 |    --     |    32    |    1.03M    | 10852 |   c4c5    |
| **gpu mcts v0.4**   | 09.03.26 |    --     |    32    |    1.1M     | 11993 |   c4c5    |
| **gpu mcts v0.5**   | 09.03.26 |    --     |    45    |    1.15M    | 12176 |   c4c5    |
| **gpu mcts v0.6**   | 10.03.26 |    --     |    29    |    955K     | 10052 |   c4c5    |
| **gpu mcts v0.6.1** | 10.03.26 |    --     |    29    |    960K     | 10100 |   c4c5    |
| **gpu mcts v0.7**   | 10.03.26 |    --     |    34    |    863K     | 9085  |   c4c5    |
| **gpu mcts v0.7.1** | 11.03.26 |    --     |    36    |    400K     | 4210  |   c4c5    |
---

## 🚀 Version-to-Version Progress (Pawn Endgame)
| Version             | Date     | Max Depth | Seldepth | Total Nodes |  NPS  | Best Move |
|:--------------------|:---------|:---------:|:--------:|:-----------:|:-----:|:---------:|
| **v0.1**            | 10.02.26 |    11     |    11    |   489.4M    | 5.15M |   g2xh3   |
| **v0.2**            | 10.02.26 |    10     |    28    |    976M     | 10.3M |   g2xh3   |
| **v0.2.1**          | 10.02.26 |    13     |    30    |    923M     | 9.7M  |   g2xh3   |
| **v0.3**            | 11.02.26 |    13     |    30    |    750M     | 7.9M  |   g2xh3   |
| **v0.4**            | 11.02.26 |    24     |    32    |    550M     | 5.8M  |   g2xh3   |
| **v1.0**            | 17.02.26 |    23     |    31    |    438M     | 4.6M  |   g2xh3   |
| **gpu mcts v0.1**   | 07.03.26 |    --     |    27    |     87K     |  917  |   g2xh3   |
| **gpu mcts v0.1.1** | 08.03.26 |    --     |    31    |    153K     | 1612  |   g2xh3   |
| **gpu mcts v0.2**   | 08.03.26 |    --     |    37    |    2.31M    | 24319 |   g2xh3   |
| **gpu mcts v0.2.1** | 08.03.26 |    --     |    37    |    2.3M     | 24224 |   g2xh3   |
| **gpu mcts v0.2.2** | 09.03.26 |    --     |    35    |     2M      | 21449 |   g2xh3   |
| **gpu mcts v0.2.3** | 09.03.26 |    --     |    39    |    2.22M    | 23421 |   g2xh3   |
| **gpu mcts v0.3**   | 09.03.26 |    --     |    31    |    1.18M    | 12454 |   g2xh3   |
| **gpu mcts v0.4**   | 09.03.26 |    --     |    31    |    1.3M     | 13912 |   g2xh3   |
| **gpu mcts v0.5**   | 09.03.26 |    --     |    30    |    1.26M    | 13323 |   g2xh3   |
| **gpu mcts v0.6**   | 10.03.26 |    --     |    28    |    1.08M    | 11447 |   g2xh3   |
| **gpu mcts v0.6.1** | 10.03.26 |    --     |    28    |    1.12M    | 11841 |   g2xh3   |
| **gpu mcts v0.7**   | 10.03.26 |    --     |    18    |    1.24M    | 13069 |   g2xh3   |
| **gpu mcts v0.7.1** | 11.03.26 |    --     |    17    |    544K     | 5726  |   g2xh3   |
---

## SE vs Residual blocks
| Engine1              | Engine2                | Total Games | Stats for Engine 1 (W-L-D) |
|:---------------------|:-----------------------|:-----------:|:--------------------------:|
| **gpu mcts v0.2.2**  | **gpu mcts v0.3**      |     20      |         2 - 3 - 15         |
| **gpu mcts v0.3 se** | **gpu mcts v0.4 se**   |     20      |         1 - 2 - 17         |
| **gpu mcts v0.5 se** | **gpu mcts v0.6.1 se** |     20      |         6 - 4 - 10         |
| **gpu mcts v0.8 se** | **gpu mcts v0.7 se**   |     24      |         20 - 0 - 4         |


Rank Name                             Elo        +/-       nElo        +/-      Games      Score       Draw           Ptnml(0-2)
1 mcts_0-7-1 SE                 168.40      72.38     243.68      87.91         60      72.5%      26.7%     [0, 2, 8, 11, 9]
2 mcts_v0-5 SE                   82.59      68.34     111.94      87.91         60      61.7%      33.3%    [2, 2, 10, 12, 4]
3 mcts_v0-6-1 SE               -101.21      70.28    -136.15      87.91         60      35.8%      33.3%    [6, 10, 10, 3, 1]
4 mcts_v0-7 SE                 -147.19      62.61    -236.04      87.91         60      30.0%      26.7%     [6, 14, 8, 2, 0]
--------------------------------------------------
Finished match
Total Time: 09:30:52 (hours:minutes:seconds)


## Tested Engines
| Engine            | ELO  |
|:------------------|:----:|
| pigeon 1.5.1      | 1753 |
| BikJump 2.0       | 2061 |
| KhepriChess 4.0.1 | 2201 |
| Fornax 0.4        | 2466 |
| Fruit 2.1         | 2685 |

--------------------------------------------------
Results of current vs pigeon-1.5.1 (40/900, NULL, NULL - 512MB):
Elo: 449.35 +/- 224.26, nElo: 702.71 +/- 96.30
LOS: 100.00 %, DrawRatio: 8.00 %, PairsRatio: inf
Games: 50, Wins: 44, Losses: 1, Draws: 5, Points: 46.5 (93.00 %)
Ptnml(0-2): [0, 0, 2, 3, 20], WL/DD Ratio: 1.00
--------------------------------------------------
Finished match
Total Time: 03:24:59 (hours:minutes:seconds)

--------------------------------------------------
Results of current vs bikjump (40/900, NULL, 512MB, UHO_2024_6mvs_+085_+094.pgn):
Elo: 449.35 +/- 175.96, nElo: 796.29 +/- 96.30
LOS: 100.00 %, DrawRatio: 4.00 %, PairsRatio: inf
Games: 50, Wins: 44, Losses: 1, Draws: 5, Points: 46.5 (93.00 %)
Ptnml(0-2): [0, 0, 1, 5, 19], WL/DD Ratio: inf
--------------------------------------------------
Finished match
Total Time: 03:42:58 (hours:minutes:seconds)


Results of current vs fornax (40/900, NULL, 512MB):
Elo: -155.54 +/- 92.89, nElo: -190.43 +/- 96.30
LOS: 0.01 %, DrawRatio: 20.00 %, PairsRatio: 0.25
Games: 50, Wins: 8, Losses: 29, Draws: 13, Points: 14.5 (29.00 %)
Ptnml(0-2): [9, 7, 5, 4, 0], WL/DD Ratio: 4.00
--------------------------------------------------

--------------------------------------------------
Results of current vs kheprichess (40/900, NULL, 512MB):
Elo: 56.07 +/- 58.97, nElo: 94.13 +/- 96.30
LOS: 97.23 %, DrawRatio: 44.00 %, PairsRatio: 2.50
Games: 50, Wins: 23, Losses: 15, Draws: 12, Points: 29.0 (58.00 %)
Ptnml(0-2): [0, 4, 11, 8, 2], WL/DD Ratio: inf
--------------------------------------------------
Finished match
Total Time: 04:56:29 (hours:minutes:seconds)


Finished game 50 (fruit21 vs current): 1-0 {White mates}
--------------------------------------------------
Results of current vs fruit21 (40/900, NULL, 512MB):
Elo: -477.99 +/- 339.64, nElo: -738.93 +/- 96.30
LOS: 0.00 %, DrawRatio: 8.00 %, PairsRatio: 0.00
Games: 50, Wins: 2, Losses: 46, Draws: 2, Points: 3.0 (6.00 %)
Ptnml(0-2): [21, 2, 2, 0, 0], WL/DD Ratio: inf
--------------------------------------------------
Finished match
Total Time: 04:28:41 (hours:minutes:seconds)



## 📊 Strength Measurement (Self-Play Matches)
| Matchup                   |    Score     | Games | $\Delta Elo$ |
|:--------------------------|:------------:|:-----:|:------------:|
| v1.0 vs pigeon 1.5.1      |  44 - 5 - 1  |  50   |   + 449.35   |
| v1.0 vs BikJump 2.0       |  47 - 2 - 1  |  50   |   + 552.08   |
| v1.0 vs kheprichess 4.0.1 | 23 - 12 - 15 |  50   |    +56.07    |
| v1.0 vs Fornax 0.4        | 8 - 13 - 29  |  50   |   - 155.54   |
| v1.0 vs Fruit 2.1         |  2 - 2 - 46  |  50   |   - 477.99   |


Results of medium vs large (40/600, NULL, 1024MB, UHO_2024_6mvs_+085_+094.pgn):
Elo: -88.74 +/- 160.02, nElo: -95.63 +/- 152.27
LOS: 10.92 %, DrawRatio: 30.00 %, PairsRatio: 0.40
Games: 20, Wins: 4, Losses: 9, Draws: 7, Points: 7.5 (37.50 %)
Ptnml(0-2): [3, 2, 3, 1, 1], WL/DD Ratio: 0.50
--------------------------------------------------


