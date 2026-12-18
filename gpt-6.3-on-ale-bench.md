# GPT-6.3 Astra Max on ALE-Bench

In [Part 1 of our GPT-6.2 review](https://github.com/njims/articles/blob/main/gpt-6.2-on-ale-bench-part-1.md), we described 14 [ALE-Bench](https://sakanaai.github.io/ALE-Bench-Leaderboard/) problems. By the end of [Part 2](https://github.com/njims/articles/blob/main/gpt-6.2-on-ale-bench-part-2.md#conclusion), humans still held the best individual scores we had found on **nine of them**.

AHC008, AHC011, AHC014, AHC030, AHC031, AHC033, AHC038, AHC040 and AHC045.

On seven of them, the contest winner was still ahead. On AHC011 and AHC030, GPT-6.2 had beaten every contestant, but the problem writer, wata, had scored higher.

How many of those nine human scores can GPT-6.3 Astra Max beat? We’ll revisit each problem, starting with the improvement over the previous AI record and then looking at how the solution works.

For the contests the author knows best, we’ll go into more detail and test which parts of the solution make the biggest difference.

## 1/9 [AHC008](https://atcoder.jp/contests/ahc008/standings) — [Territory](https://atcoder.jp/contests/ahc008/tasks/ahc008_a?lang=en)

Of the nine remaining problems, **Territory was the one AI struggled with most**. GPT-6.2 Astra Max placed 30th here. On the other eight, it placed fifth or better.

**GPT-6.3 Astra Max improved on the previous best AI score by 23.21%**, moving into first place and beating contest winner [wleite](https://atcoder.jp/contests/ahc008/submissions/77750272) by **5.07%**.

Territory uses absolute scoring. Each submission’s total is the sum of its scores across 2,000 system tests.

| Submission | Solver | Total score | Contest rank |
|---|---|---:|---:|
| Previous AI best | GPT-6.2 Astra Max ×16 | 104,027,479,891 | 30 |
| Contest winner | wleite | 121,980,050,607 | 1 |
| New AI best | GPT-6.3 Astra Max ×16 | 128,168,297,627 | 1 |

### How wleite won

Wleite built rows of narrow traps with an opening at each end. His program predicted where pets were likely to go over the next 25 turns and sent pairs of people to guard promising traps. Once a pet moved far enough inside, the two guards could seal both ends on the same turn.

### Why GPT-6.3 builds diagonal fences

Wleite’s traps have straight sides. GPT-6.3 takes advantage of a quirk of the grid. People and pets can only move up, down, left or right, so **two wall squares that touch at a corner form a continuous barrier**. Each new square in a diagonal fence extends it by both a row and a column.

GPT-6.3 builds parallel diagonal fences with narrow passages between them. It lines up gaps across the fences to create four routes where people can cross from one passage to another. It can also leave out sections of a fence and fill them in later if a pet enters the area.

To decide which passages to close, the solver simulates up to 64 paths per pet over the next 24 turns. It looks for small areas where the team can block every exit at once. Sometimes a guard can step farther into a passage before closing it, leaving more space for the team.

That was enough to beat every contestant. But contest administrator wata submitted an even stronger AI-assisted solution.

### How wata’s solution saves space

wata’s program also builds diagonal fences, but they’re much shorter. It leaves many traps one or two walls short and waits to see where the pets go.

**Which diagonal?** Imagine coloring the board like a chessboard. Every square on a diagonal has the same color. A pig moves twice per turn, so it always ends on its starting color. A guard can’t close a gate on or next to a pet. Put the gate on the pig’s color and the pig can only block it by standing on it. The solver uses the pets’ starting positions to choose which color to build on.

**When should we finish a trap?** Adding a side wall can make a trap easier to seal, but it might also block the pet’s way in. The solver simulates both layouts and uses neural networks trained on simulated games to decide whether to build now or wait.

**How much is a turn worth?** The networks estimate how much territory the team can keep with eight extra turns and with eight fewer. Dividing the difference by 16 gives a value in **squares per turn**. That tells the solver how much space it’s worth giving up to catch a pet now.

### Three ways to trap the same 18 pets

Here are the final boards for seed 12 from [AtCoder’s visualizer](https://img.atcoder.jp/ahc008/f828b9475ffb41d54f05619db6ccbd4f.html?lang=en). All three solutions trapped every pet.

| wleite · contest winner | GPT-6.3 Astra Max | wata · AI-assisted |
|:---:|:---:|:---:|
| [![Four bands of narrow traps](images/ahc008/seed12-wleite.png)](images/ahc008/seed12-wleite.png) | [![Parallel diagonal fences with gaps between sections](images/ahc008/seed12-gpt-6.3.png)](images/ahc008/seed12-gpt-6.3.png) | [![Small clusters of walls with wide open spaces between them](images/ahc008/seed12-wata-ai.png)](images/ahc008/seed12-wata-ai.png) |
| 268 walls | 210 walls | 119 walls |
| **563 reachable squares** | **590 reachable squares** | **694 reachable squares** |

**Does AI win?** Yes. GPT-6.3 beat every original contestant.

## 2/9 [AHC011](https://atcoder.jp/contests/ahc011/standings) — [Sliding Tree Puzzle](https://atcoder.jp/contests/ahc011/tasks/ahc011_a?lang=en)

GPT-6.2 had already beaten [nikaj’s winning contest submission](https://atcoder.jp/contests/ahc011/submissions/77751621). The remaining score to beat belonged to the problem writer, [wata](https://atcoder.jp/contests/ahc011/submissions/32268527).

**GPT-6.3 Astra Max improved on the previous ALE-Bench record by 1.76% and beat wata by 1.70% overall.**

Like AHC008, AHC011 uses absolute scoring. Each submission’s total is the sum of its scores across 3,000 system tests.

| Solver | Source | Total score |
|---|---|---:|
| GPT-6.2 Astra Max ×16 | ALE-Bench | 2,705,766,948 |
| wata | AtCoder | 2,707,344,334 |
| GPT-6.3 Astra Max ×16 | ALE-Bench | **2,753,433,890** |

ALE-Bench publishes only the totals for AHC011. In local runs on 80 system tests per board size, **GPT-6.3 beat wata’s official average on the same tests at every size.** Its lead grew as the boards got larger.

| Board size | GPT-6.3 vs. wata |
|---|---:|
| 6×6 | +0.59% |
| 7×7 | +1.27% |
| 8×8 | +1.86% |
| 9×9 | +2.16% |
| 10×10 | +2.59% |

### How GPT-6.3 solves it

nikaj, wata and GPT-6.3 all use simulated annealing to choose target trees, then beam search to reach them.

GPT-6.3 also builds trees one square at a time. It uses the Hungarian algorithm to match tiles to destinations of the same shape. If the assignment has the wrong parity, swapping two identical tiles’ destinations makes it solvable.

### Whole-board beam search

GPT-6.2 used **nested beam search**. The outer search chose a boundary row or column. Once the inner search made the starting and target boards agree on that line, the solver locked it and worked inward.

**Like nikaj and wata, GPT-6.3 keeps the whole board in play.** Even when we gave it GPT-6.2’s exact target trees, it found shorter routes on almost every board we tested.

Several ideas seem to work together.

- **Evaluation.** GPT-6.3 combines nikaj’s Manhattan distance and penalties for isolated tiles with wata’s squared distances and penalties for pairs that need to swap places. All three penalize tiles in the right row or column but in the wrong order.
- **Pruning.** Suppose both halves need work, but every tile is in the correct half. Moving the blank across the middle forces a tile into the wrong half and back, costing at least two extra moves. GPT-6.3 tracks such boundaries after each slide to rule out uncompetitive routes.
- **Repeated searches.** GPT-6.3 varies the beam width, evaluation weights and search direction. A route discarded early going forward may survive going backward. Several trees can even share one backward search toward the input board.
- **Route guidance.** The solver reserves a place in the beam for an earlier solution. If another branch reaches a later position sooner, it can reuse the rest of that solution.

**Final cleanup.** GPT-6.3 tries finishing at a different tree or shortening sections of its best route. When we disabled route guidance during the main search, cleanup recovered most of the lost ground.

**Does AI win?** Yes. GPT-6.3 already beat wata on average with just its top-ranked tree, before cleanup. Trying more trees and refining the route widened the lead.

## 3/9 [AHC014](https://atcoder.jp/contests/ahc014/standings) — [RectJoin](https://atcoder.jp/contests/ahc014/tasks/ahc014_a?lang=en)

**GPT-6.3 Astra Max improved on the previous AI record by 4.44%**, moving from fourth to third. The gap to contest winner bowwowforeach shrank from **4.46% to 0.21%**.

RectJoin uses absolute scoring, so we can compare totals across all 2,000 system tests directly.

Even if GPT-6.3 beat the contest winner, it would still have to beat **wata**, whose solution scored **3,217,286,230** outside the contest standings.

| Solver | Entry | Total score |
|---|---|---:|
| wata | Outside the standings | **3,217,286,230** |
| bowwowforeach | [Contest winner](https://atcoder.jp/contests/ahc014/results) | 3,122,399,998 |
| ynasu | Contest runner-up | 3,121,433,231 |
| GPT-6.3 Astra Max ×16 | ALE-Bench | 3,115,734,272 |
| GPT-6.2 Astra Max ×16 | ALE-Bench | 2,983,240,271 |

**Does AI win?** No. GPT-6.3 still trails wata by **3.16%**.

## 4/9 [AHC030](https://atcoder.jp/contests/ahc030/standings) — [Polyomino Mining](https://atcoder.jp/contests/ahc030/tasks/ahc030_a?lang=en)

**GPT-6.3 Astra Max improved on GPT-6.2’s best score by 1.33%.** GPT-6.2 had already beaten every contestant. The remaining score to beat belonged to the problem writer, wata.

AHC030 uses relative scoring. Each test rewards you according to how close your cost is to the lowest cost anyone achieved on that test. We added [wata’s results](https://img.atcoder.jp/ahc_standings/ahc030/wata.csv) to the ALE-Bench rankings and recalculated the scores.

GPT-6.3 beat wata on **1,717 of 3,000 tests**. The turning point was the number of oil fields. GPT-6.3 led on average at every field count from 2 through 11, and wata led at every count from 12 through 20.

| Oil fields | Tests | GPT-6.3 vs. wata |
|---|---:|---:|
| 2–11 | 2,603 | +6.10% |
| 12–20 | 397 | −41.43% |
| **Overall** | **3,000** | **−0.49%** |

**Does AI win?** No. wata’s lead on just 397 tests outweighed GPT-6.3’s advantage on the other 2,603.

## 5/9 [AHC031](https://atcoder.jp/contests/ahc031/standings) — [Event Hall](https://atcoder.jp/contests/ahc031/tasks/ahc031_a?lang=en)

**GPT-6.3 Astra Max improved on GPT-6.2’s best score by 35.46% and beat contest winner [saharan](https://blog.oimo.io/2024/04/07/ahc031/) by 22.09%.**

Event Hall’s parameters vary widely, and the strongest human solution depended on the combination of bookings and free space. Even when we picked the best human score separately for each test, **GPT-6.3 beat the combined total by 5.95%**.

We measure **free space (E)** as the share of the hall left unrequested, averaged over the event. Across the 2,000 tests, it ranged from **0.24% to 28.33%**.

### Which human solution scored highest?

We sorted the tests by free space into five rows of 400. Within each row, we sorted by **bookings per day (N)** and split the tests into four equal groups, breaking ties by test number. **Each cell covers 100 tests**, and both tables use the same groups.

The first table shows the [contestant with the highest total score](https://img.atcoder.jp/ahc_standings/index.html?contest=ahc031) in each group.

| Free space (E) | Fewest bookings | 2nd quartile | 3rd quartile | Most bookings |
|---|---|---|---|---|
| Under 1.87% | carrot46 | saharan | Shibuyap | Shibuyap |
| 1.87% to <5.17% | saharan | saharan | saharan | saharan |
| 5.17% to <10.12% | saharan | bowwowforeach | bowwowforeach | bowwowforeach |
| 10.12% to <16.73% | saharan | bowwowforeach | bowwowforeach | bowwowforeach |
| 16.73% or more | bowwowforeach | yochan | bowwowforeach | yochan |

### Where GPT-6.3 gained ground

GPT-6.3 beat the individual group winner in **16 of 20 groups**. The table below compares GPT-6.3 with the sum of the best human scores on each of the 100 tests in a group. GPT-6.3 led in **15 of 20**.

| Free space (E) | Fewest bookings | 2nd quartile | 3rd quartile | Most bookings |
|---|---:|---:|---:|---:|
| Under 1.87% | +11.56% | +16.52% | +5.94% | −2.92% |
| 1.87% to <5.17% | +9.66% | +3.99% | −4.09% | −5.72% |
| 5.17% to <10.12% | +11.27% | +2.25% | −2.33% | −2.77% |
| 10.12% to <16.73% | +9.83% | +5.34% | +7.13% | +6.99% |
| 16.73% or more | +12.07% | +11.85% | +10.93% | +18.15% |

GPT-6.3 fell behind only in the two busiest columns, and only when less than 10.12% of the hall was free.

### How the two solutions reuse walls

Let’s compare GPT-6.3’s solution with saharan’s winning submission.

saharan used simulated annealing twice, first to divide the hall into narrow vertical strips, then to arrange each day’s bookings inside them. The long vertical walls stay in place. Whenever two consecutive days allow a horizontal wall at the same height, the solver tries to keep it there too.

In [the contest write-up](https://blog.oimo.io/2024/04/07/ahc031/), saharan suggested that adjusting strip widths throughout the second search might help when there’s plenty of free space. The winning solution only tried this when the search stalled.

**GPT-6.3 actually uses that idea.** It tries narrowing strips where walls move often and giving the extra width to strips where walls rarely move. Shorter walls cost less to move.

GPT-6.3 also plans wall changes across several days at once. It removes one divider per day and finds all the places it could go, even in another strip, while still fitting every booking. **Dynamic programming** then picks the cheapest sequence of wall positions across those days.

**Does AI win?** Yes.

## 6/9 [AHC033](https://atcoder.jp/contests/ahc033/standings) — [Container Handling with Cranes](https://atcoder.jp/contests/ahc033/tasks/ahc033_a?lang=en)

**GPT-6.3 Astra Max ×4 improved on GPT-6.2’s best ALE-Bench score by 1.70%**, moving from fourth to first and beating contest winner [bowwowforeach](https://atcoder.jp/contests/ahc033/results) by **0.65%**.

### When does a crane choose its route?

Let’s compare GPT-6.3’s solution with [bowwowforeach’s winning approach](https://bowwowforeach.hatenablog.com/entry/2024/05/30/210002).

bowwowforeach used dynamic programming to find pickup orders that minimize how often containers need to be set aside. A beam search then assigned jobs to cranes, allowing a few extra stops if they kept cranes from sitting idle.

Both beam searches use a 32-bit mask to track which squares a crane can reach on each turn. Once bowwowforeach’s solver assigns a job, it reserves one route. **GPT-6.3 can fix the pickup and drop-off times while keeping several routes open.**

![Crane A can reach the flag in two moves. Going right first would put both cranes on the same square. Going down first lets both arrive on time.](images/ahc033/open-routes.png)

Suppose crane B needs the upper middle square on the first move. GPT-6.3 can send A down first and keep the same drop-off time.

GPT-6.3 then uses promising schedules to guide further beam searches. Finally, it uses simulated annealing to swap jobs between cranes and change where containers wait.

**Does AI win?** Yes. Even if we take the best human result on each test, GPT-6.3 still leads by **0.23%** overall.

## 7/9 [AHC038](https://atcoder.jp/contests/ahc038/standings) — [Tree Robot Arm](https://atcoder.jp/contests/ahc038/tasks/ahc038_a?lang=en)

**GPT-6.3 Astra Max ×16 improved on GPT-6.2’s best ALE-Bench score by 6.94%**, moving from fourth to first and beating contest winner [nikaj](https://atcoder.jp/contests/ahc038/results) by **3.37%**.

### How the contest winner designed and controlled the arm

For a fixed vertex limit V, the solver looks up arm designs for board sizes **N, N + 1 and N − 1** and tries all three on the original board. If a neighboring size gives the same design as N, it lengthens the first segment by one square for N + 1 or shortens it by one for N − 1.

At **N = 24 and V = 9**, all three table entries are identical, so the solver tries **(7, 5, 3)**, **(8, 5, 3)** and **(6, 5, 3)** as the lengths of the arm’s main segments.

For each design, the **beam search** starts with every possible base position. Each turn, it tries different base moves and joint rotations, then greedily assigns pickups and drop-offs to the fingertips. **Hard-to-reach squares earn more credit**, especially when reaching them leaves the other fingers little to do.

One trick is to **revise the previous turn**. If a finger needs to turn 180° and was idle last turn, the solver can rotate it 90° then and another 90° now. This works for a whole branch if all its fingertips were idle.

If enough time remains, the solver runs another search on the best design with a wider beam and slightly different weights.

### Does GPT-6.3 choose better arms?

GPT-6.3 generates random arms and modifies promising ones by changing segment lengths or moving fingers between branches. Short beam searches help it choose which designs deserve a wider search. Like the contest winner, it keeps the arm design fixed during each search and can revise an idle finger’s previous rotation.

To see how much the design mattered, we saved both solvers’ chosen arms on each board. We then ran both solvers from scratch with each arm under the same time limit.

GPT-6.3 scored higher overall with either set of arms. Swapping designs barely affected its score, while the contest winner’s solver did worse with GPT-6.3’s arms. **Most of GPT-6.3’s lead comes from how it uses the arm.**

### What does GPT-6.3 do differently?

GPT-6.3 runs many beam searches on the same arm. Some start from the target board and work backward. It also tries to shorten promising plans by rebuilding parts of them or removing entire turns.

Suppose two plans have completed the same pickups and drop-offs. The winning submission gives them equal credit because each square has a fixed weight. GPT-6.3 can prefer the plan that leaves the base closer to the remaining work. It also rewards clearing the last pickup or drop-off in an area.

To assign pickups, GPT-6.3 uses **bipartite matching**. If finger 6 can reach A or B and finger 7 can only reach A, a greedy choice of A for finger 6 leaves finger 7 idle. Matching gives B to finger 6 and A to finger 7.

**What if finger 7 reaches A sixteen turns later?**

In one of our runs, the plan was for finger 6 to pick up A on turn 1. While planning turn 2, the solver noticed that finger 6 could have picked up B and still made the same drop-off.

![Finger 6 can pick up A or B on turn 1. When finger 7 reaches A on turn 17, the solver assigns B to finger 6.](images/ahc038/retroactive-reassignment.png)

Normally, keeping both choices would take two beam states. GPT-6.3 kept **both in one state**. One pickup remained, and either A or B would do.

When finger 7 reached A on turn 17, the solver gave it A and changed finger 6’s first pickup to B. The arm ended turn 2 in the same pose either way, so turns 3 through 16 stayed unchanged. One late move can even trigger a chain of such **retroactive reassignments**.

We saw a similar idea in AHC033. There, GPT-6.3 kept several routes open for a crane. Here, it keeps several squares open for a fingertip.

### Which changes improved the score?

With nikaj’s arms fixed, forward searches alone worked just as well as mixing in backward ones. Repeated searches helped most on the smallest arms (V = 5). GPT-6.3 kept most of its lead even with **one wide forward beam** and no final cleanup.

We then gave both solvers the same arm and beam width and ran one forward search each. When we disabled retroactive reassignment in GPT-6.3, **the contest winner’s solver pulled ahead**.

We tried the reverse by adding a simplified version to the winning submission. Each pickup or drop-off could have one alternative square, reachable on the same turn by rotating just the fingertip.

**Even this simplified version closed almost the entire gap between the two beam searches.** Under the same time limit, the modified solver still gained nearly as much despite having to use a narrower final beam.

**Does AI win?** Yes. Even if we take the best human score on each of the 2,000 tests, GPT-6.3 leads by **2.68%** overall.

## 8/9 [AHC040](https://atcoder.jp/contests/ahc040/standings) — [Packing Uncertain Rectangles](https://atcoder.jp/contests/ahc040/tasks/ahc040_a?lang=en)

**GPT-6.3 Astra Max ×16 improved on GPT-6.2’s best ALE-Bench score by 1.63%**, moving from second to first and beating contest winner [chokudai](https://atcoder.jp/contests/ahc040/results) by **1.62%**.

Of the 125 tests GPT-6.3 lost to chokudai, **122 had fewer attempts (T) than rectangles (N)**.

### How many attempts should you spend measuring?

chokudai usually reserves the last 20 attempts for packing. GPT-6.3 adjusts that number based on N, T and the noise level, spending more turns measuring than chokudai on **69.1% of the tests**.

### How much can one measurement tell you?

Halfway through test 1895, both solvers were still measuring.

![Attempt 27 on test 1895. chokudai builds an L along the top and left edges. GPT-6.3 also places rectangles inside the box, where they can block each other.](images/ahc040/test1895-queries.png)

chokudai arranges randomly rotated rectangles in an L. He combines the noisy row widths and column heights from many queries to estimate each rectangle’s dimensions.

GPT-6.3 chooses which sums to measure based on how much it expects to learn. By arranging collisions, it can get **both a sum and a height comparison from the same reply**.

On attempt 42, GPT-6.3 placed a wide rectangle (23) directly below a narrow one (22), then slid rectangle 24 in from the right. The initial measurements made 24 look taller than 22. In fact, 24 was shorter and slid past 23 to stop against 22.

![Detail of GPT-6.3’s query on attempt 42. Rectangle 24 stops against 22. If it were taller than 22, it would hit 23 first, increasing the full box width from 822,799 to 880,138.](images/ahc040/test1895-height-comparison.png)

If 24 were even one unit taller than 22, it would hit 23 first, making the box **57,339 units wider**. The judge reported **833,847**, a much closer match to the narrower layout.

With the same number of queries, GPT-6.3’s average estimation error was roughly half of chokudai’s. Giving those estimates to chokudai’s solver improved its score on 100 of 120 tests. Disabling collision-based comparisons raised GPT-6.3’s error by **34%**.

### How do those comparisons help with packing?

A tiny error can change where a rectangle stops and shift everything lined up behind it. GPT-6.3’s beam search penalizes tight fits where that might happen. If an earlier query has already established which edge comes first, the search drops that penalty.

The two beam searches also consider different layouts. chokudai starts a new row or extends an existing one. GPT-6.3 tracks the outline of the packing, so it can stack two short rectangles beside a tall one by aligning both with its right edge.

Allowing edge reuse improved GPT-6.3’s score on 72 of 80 tests with **T ≥ N**. With fewer attempts, the benefit was unclear.

chokudai ranks layouts by their median simulated score. Since only the best attempt counts, GPT-6.3 looks for layouts that **succeed where earlier attempts struggled**. Each reply helps it update which dimensions seem most likely.

**Does AI win?** Yes. Even if we take the best human score on each of the 3,000 tests, GPT-6.3 leads by **0.98%** overall.

## 9/9 [AHC045](https://atcoder.jp/contests/ahc045/standings) — [Oracle-Guided Road Network Planning](https://atcoder.jp/contests/ahc045/tasks/ahc045_a?lang=en)

**GPT-6.3 Astra Max ×16 improved on GPT-6.2’s best ALE-Bench score by 5.41%**, moving from fifth to first and beating contest winner [nikaj](https://atcoder.jp/contests/ahc045/results) by **1.25%**.

Both solutions have three stages. GPT-6.3 was better overall at **choosing queries** and **estimating distances** from the replies. The contest winner had a slight edge at **grouping the cities and building the trees**.

### Why did smaller queries favor GPT-6.3?

GPT-6.3’s lead was largest when the limit was **three cities per query (L = 3)**. By **L = 12**, the two were nearly tied. **nikaj led at L = 13, 14 and 15.**

| Query limit (L) | GPT-6.3 wins / tests | GPT-6.3 score vs. nikaj |
|---:|---:|---:|
| 3 | 238 / 238 | +6.01% |
| 4 | 220 / 233 | +3.64% |
| 5 | 208 / 230 | +2.33% |
| 6 | 202 / 220 | +1.91% |
| 7 | 199 / 229 | +1.35% |
| 8 | 182 / 205 | +1.07% |
| 9 | 226 / 243 | +1.19% |
| 10 | 201 / 237 | +0.63% |
| 11 | 186 / 243 | +0.43% |
| 12 | 136 / 217 | +0.02% |
| 13 | 109 / 259 | −0.44% |
| 14 | 63 / 233 | −0.62% |
| 15 | 44 / 213 | −0.92% |
| **Overall** | **2,214 / 3,000** | **+1.25%** |

At L = 3, nikaj scored zero on one test. Excluding it, GPT-6.3 still won every test and led by **5.56%**.

Both solvers get 400 queries regardless of L. At **L = 3**, the reply identifies the triangle’s longest side by leaving it out of the minimum spanning tree.

The [winning solution](https://atcoder.jp/contests/ahc045/editorial/12674) chooses the candidate triangle that maximizes the **entropy** of the predicted reply. Ideally, each side is longest on a third of the simulated maps. But if all three sides are nearly equal in length, guessing wrong costs very little.

GPT-6.3 estimates **how much road length the answer could save**. A query about A, B and C can reveal enough about A’s location to change which nearby city it should connect to, even if none of the triangle’s roads end up in the final network.

This calculation is especially practical for small queries. There are only **3 possible replies for three cities** and **16 for four**. GPT-6.3 groups simulated maps by the reply they predict, then estimates the cheapest connections for each group. With five cities there are already 125 possible replies, so GPT-6.3 switches to an approximation.

### How do they estimate road lengths?

If the judge returns AB and BC, then AC must be at least as long as either road. Both solvers use these comparisons to refine simulated maps. The winning solution moves one city at a time and accepts a move if the total penalty for violated comparisons doesn’t increase.

GPT-6.3 uses **Metropolis sampling**, sometimes accepting a higher penalty to explore other plausible maps. To move a city, it picks a random direction and uses the city’s bounding rectangle and known distance comparisons to work out how far it can go. It can also move several cities together, preserving the distances between them.

For nearby cities, nikaj uses the **root mean square** of the sampled distances. Squaring gives more weight to longer distances, effectively penalizing uncertain roads. GPT-6.3 uses the **arithmetic mean** to estimate each road’s expected cost, then corrects estimates that contradict the judge’s replies.

Suppose a road measures 100 on half the maps and 700 on the rest. The root mean square is **500**, while the average is **400**. If another road always costs 450, the two solvers prefer different roads.

**Does AI win?** Yes. Even if we take the best human score on each of the 3,000 tests, GPT-6.3 leads by **0.88%** overall.

## Conclusion

GPT-6.3 performed much better than GPT-6.2 overall. Even after removing all whitespace, GPT-6.3’s best submissions on the nine problems we reviewed contained **about 2.5 times as much source code**.

GPT-6.3 beat **7 of the 9 human scores** that were still ahead after our last review.

Both remaining scores belong to **wata**. GPT-6.3 trails by **3.16% on AHC014 (RectJoin)** and **0.49% on AHC030 (Polyomino Mining)**.

AHC014 is the only one of the nine where the original contest winner is still ahead, and bowwowforeach’s lead is just **0.21%**.

Given more time to test different approaches and refine its solutions, GPT-6.3 might beat both of wata’s scores. For this review, though, we’re sticking to the scores GPT-6.3 achieved under ALE-Bench’s standard conditions.
