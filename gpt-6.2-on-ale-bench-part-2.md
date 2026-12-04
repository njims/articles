# GPT-6.2 on ALE-Bench, Part 2

In Part 1, we reviewed the 14 ALE-Bench problems where earlier models had yet to beat the best human contestant. GPT-6.2 finished with five wins, two partial wins, and seven losses. [Read Part 1](gpt-6.2-on-ale-bench-part-1.md)

In Part 2, we take a closer look at two contests the author knows well. On **AHC011 (Sliding Tree Puzzle)**, GPT-6.2 beat nikaj’s winning contest submission on ALE-Bench. On **AHC019 (Silhouette Block Puzzle Creation)**, it outscored every individual human submission, while the reference built from the best human result on each test case scored higher overall.

We’ll compare the AI and human solutions on both problems, then give our final verdict on GPT-6.2’s performance across all 14.

## [AHC011](https://atcoder.jp/contests/ahc011/standings) — [Sliding Tree Puzzle](https://atcoder.jp/contests/ahc011/tasks/ahc011_a)

An `N × N` board holds tiles with branches pointing up, down, left, or right, plus one empty square. Each move slides an adjacent tile into that square, and two neighboring tiles connect when their branches point toward each other. After at most `2N³` moves, the score rewards the size of the largest connected component without cycles. Once all tiles form a single tree, fewer moves earn a higher score.

We’ll compare GPT-6.2 Astra Max’s top-scoring ALE-Bench solution, nikaj’s winning contest submission, and the solution by the problem’s writer, [wata](https://x.com/wata_orz/status/1533388452799991810).

### Official system-test results

AtCoder’s system test contains 3,000 boards, with 600 of each size. Percentages compare each average score with the highest average in its row. We count a board as incomplete if its largest tree covers fewer than all the tiles. nikaj left one tree incomplete, on the 10×10 case `test_0024`, and earned partial credit. The solution by wata completed all 3,000 boards. [nikaj’s official results](https://atcoder.jp/contests/ahc011/submissions/77751621) · [wata’s official results](https://atcoder.jp/contests/ahc011/submissions/32268527)

| Board size | nikaj average score | nikaj incomplete | wata average score | wata incomplete |
| --- | ---: | ---: | ---: | ---: |
| 6×6 | 889,591.07 (99.51%) | 0 | 893,960.26 (100.00%) | 0 |
| 7×7 | 896,648.44 (99.63%) | 0 | 899,962.31 (100.00%) | 0 |
| 8×8 | 898,712.60 (99.40%) | 0 | 904,126.82 (100.00%) | 0 |
| 9×9 | 900,760.19 (99.32%) | 0 | 906,886.16 (100.00%) | 0 |
| 10×10 | 900,033.26 (99.20%) | 1 | 907,305.00 (100.00%) | 0 |
| **All sizes** | **897,149.11 (99.41%)** | **1** | **902,448.11 (100.00%)** | **0** |

### Local simulation

We simulated GPT-6.2 locally with calibrated timing. The comparisons below use official human scores on the same boards.

| Board size | GPT-6.2 average score |
| --- | ---: |
| 6×6 | 886,183.48 |
| 7×7 | 894,314.88 |
| 8×8 | 901,001.00 |
| 9×9 | 907,175.95 |
| 10×10 | 913,568.75 |
| **All sizes** | **900,448.81** |

### Shared approach

All three solutions split the puzzle into two stages.

1. **Find candidate target trees.** Each solver exchanges edges in a spanning tree to find layouts that use exactly the tiles available on the input board. It ranks these layouts by how easy they should be to reach.
2. **Slide the tiles into place.** Each solver uses beam search to find a short sequence of legal slides. With a target layout chosen, this is like solving a larger 15-puzzle where tiles of the same shape can trade destinations.

### Where the solutions differ

All three solvers use simulated annealing to search for target trees.

nikaj puts the target blank near the center and ranks layouts using Manhattan distance and penalties for tiles that must pass each other in a row or column. wata considers blank positions across the board and uses squared Euclidean distance, with penalties for ordering conflicts and pairs of tiles that need to swap. GPT-6.2 starts with the blank in the bottom-right corner and can move it during target refinement. Its weighted Manhattan cost penalizes long trips and gives the blank less weight than the other tiles.

Both human solvers run a whole-board beam search forward from the input toward a fixed target layout. GPT-6.2 uses two nested beam searches and keeps two boards in play, one reached from the input and one reached by sliding away from the target.

- **Outer beam.** It chooses a boundary row or column and which board to move to make the line match. It trims the longer dimension to keep the remaining rectangle close to square. On a 10×9 rectangle, for example, it tries the top and bottom rows. It estimates how far the needed tiles and the blank must travel, then weighs that estimate alongside the moves already spent and the work left in the rectangle. It can keep several partial plans with different locked boundaries.
- **Inner beam.** It searches one legal slide at a time, giving the selected line’s tile placements about three to four times the weight of the other placements. When both boards agree on the line and both blanks are inside the remaining rectangle, the solver can lock the line and work inward. Once the remaining boards are small enough, it connects them and undoes the slides made on the target side to reach the solved tree.

In local tests, two-ended boundary search scored **0.37% higher** than forward-only boundary search and used about **20 fewer slides on 10×10 boards**. Changing the target tree during routing had a negligible effect.

**Does AI win?** Partly. GPT-6.2 averaged 0.60% more than nikaj and 0.17% less than wata. Its performance relative to both human solutions improved as the board size increased. It trailed both on 6×6 and beat both on 10×10.

## [AHC019](https://atcoder.jp/contests/ahc019/standings) — [Silhouette Block Puzzle Creation](https://atcoder.jp/contests/ahc019/tasks/ahc019_a)

The input gives a front and a right-side silhouette for each of two 3D objects. The task is to design one set of blocks made of face-connected unit cubes and show how to assemble each object so that both views match exactly. Blocks can be rotated and rearranged between builds. The score favors large blocks reused in both objects and penalizes the volume of blocks used in only one.

Contest winner [nikaj](https://atcoder.jp/users/nikaj?contestType=heuristic) describes the winning approach in [Beam search in 3D](https://atcoder.jp/contests/ahc019/editorial/6154).

### Results

GPT-6.2 beat contest winner nikaj’s solution by **more than 3%** in our local tests and had the highest overall score of any individual solution we compared. The puzzle’s varied layouts give different approaches an advantage on different cases. The case-by-case best of the ten human submissions in our local comparison still scored higher.

### Shared approach

Both solvers build the two objects together. They grow a candidate shared block by choosing a rotation and a starting cube in each object, then running breadth-first search over pairs of cubes. A step adds two corresponding cubes when both positions fit inside their silhouettes. Each candidate records which pixels it covers in all four views. Both solvers prioritize hard-to-cover pixels and try to keep the shared blocks large and balanced. The cost of a shared block is proportional to the reciprocal of its volume, so a tiny finishing block can outweigh the gains from growing a block that is already large.

nikaj uses forward beam search to keep several valid partial assemblies after each placement. Once it has complete solutions, it applies hill climbing to the strongest ones by rebuilding blocks and transferring cubes between them.

### How GPT-6.2 rebuilds a solution

GPT-6.2 starts with valid assemblies of unit cubes and catalogs shared block placements. In its first search trials, it builds one block at a time. Most later trials pick an existing solution, remove a group of blocks, and rebuild the uncovered silhouettes. The solver varies the weights on uncovered pixels between trials and tends to remove small blocks or blocks near each other.

1. **Place one block at a time.** The solver ranks available blocks by size and by which uncovered pixels they would fill. If part of a catalogued block overlaps an occupied cube, it removes the affected cube pairs and considers the connected pieces that remain. It can also grow a new block on demand. Each greedy step commits to one placement and can then trim expendable cubes to make room for later blocks.
2. **Fit several blocks jointly.** The solver looks for two or three candidates whose combined coverage fills the remaining silhouettes, allowing the candidates to overlap at first. For each overlap in either object, a bounded depth-first search tries removing a corresponding cube pair from one block or the other. It prunes branches that lose required coverage. If a deletion splits a block, it tries keeping one connected component. nikaj also explored selecting a cover before resolving overlaps. GPT-6.2 uses this small joint search as a repair step inside the outer loop.
3. **Recombine blocks found in earlier trials.** The solver saves useful blocks from good solutions, including trimmed versions that leave more room for other blocks. A bounded depth-first search picks an uncovered pixel with few available placements, then branches on which saved block covers it. Each choice rules out blocks that overlap in either object. The search can also fit one adjustable block around the saved blocks to cover the remaining pixels.

After each successful rebuild, the solver removes redundant blocks, grows small shared blocks, and transfers cubes between blocks when that lowers the cost and preserves coverage and connectivity. It keeps the best complete solution and three exploratory solutions. The exploratory chains use simulated annealing to sometimes accept a worse rebuild, with that chance falling as the deadline approaches. The solver also gives more time to repair strategies that have recently improved the global best.

In instrumented local runs, the median was about **12,200 completed rebuilds on the annealing chains** per case. The median was about **74,500 at D = 5** and **4,700 at D = 14**.

### Why local search worked

Local search with simulated annealing was a natural approach, and many contestants tried it. Useful small changes were hard to find because both copies of each block had to stay connected and the four silhouettes had to stay covered. Those attempts fell short of the winning entry, which nikaj built around beam search. GPT-6.2 made local search work by rebuilding several blocks together and reusing placements from earlier trials. It outscored every individual solution we compared.

**Does AI win?** Yes.

## Conclusion

GPT-6.2 Astra Max improved on the best earlier model score on all 14 problems we reviewed and beat the best human contest submission on **7 of the 14**. On AHC011 and AHC030, the problem writer wata’s solutions still scored higher.

In the wins we analyzed in detail, GPT-6.2 used search strategies and combinations of techniques that differed from the human solutions we reviewed.

Against the strongest individual human solutions we compared, AI still trails on **9 of the 14 problems**.

AHC008, AHC011, AHC014, AHC030, AHC031, AHC033, AHC038, AHC040, AHC045
