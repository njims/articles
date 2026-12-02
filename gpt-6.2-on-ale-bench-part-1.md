# GPT-6.2 on ALE-Bench, Part 1

GPT-6.2, currently the best public model for complex problem solving, was added to ALE-Bench. The benchmark evaluates models on optimization problems from AtCoder Heuristic Contests. [ALE-Bench repository](https://github.com/SakanaAI/ALE-Bench) · [AtCoder Heuristic Contest archive](https://atcoder.jp/contests/archive?ratedType=3) · [Benchmark paper](https://arxiv.org/abs/2506.09050)

In the previous edition of ALE-Bench, models had outscored every human contestant on all but 14 problems. Across this series, we review those 14 one by one, looking at how much GPT-6.2 improved over the best previous model score, whether it beat the best human score, and what new approaches it used when it won.

## Problem analyses

### 1/14 [AHC001](https://atcoder.jp/contests/ahc001/standings) — [AtCoder Ad](https://atcoder.jp/contests/ahc001/tasks/ahc001_a)

**Human contest winner** · [hakomo](https://atcoder.jp/users/hakomo?contestType=heuristic) ([competition history](https://atcoder.jp/users/hakomo/history?contestType=heuristic))

Each sponsor requests an ad that covers a specific point and has a target area. The task is to place non-overlapping, axis-aligned rectangles inside a 10,000 × 10,000 square. An ad scores zero if it misses its requested point, and its score is highest when its area matches the target.

GPT-6.2 Astra Max ranked first across the published configurations with self-refine ×4. Across 1,000 private cases, it scored 0.15% above the best earlier model and about 0.077% above the human reference. The reference combines the best score on each case across in-contest human submissions.

GPT-6.2 used recursive cuts and dynamic programming to build candidate layouts. Its standout idea was using a minimum cut to combine strong placements from different layouts, clipping rectangles as needed to prevent overlap.

**Does AI win?** Yes.

### 2/14 [AHC008](https://atcoder.jp/contests/ahc008/standings) — [Territory](https://atcoder.jp/contests/ahc008/tasks/ahc008_a)

**Human contest winner** · [wleite](https://atcoder.jp/users/wleite?contestType=heuristic) ([competition history](https://atcoder.jp/users/wleite/history?contestType=heuristic))

Over 300 turns, the solver directs people to move or build barriers on a 30 × 30 grid while pets move around them. Each person scores for the area they can reach at the end, with the score halved for every pet in that area.

GPT-6.2 Astra Max was the top AI entry with self-refine ×16. Across 2,000 private cases, it scored 45.66% above the best earlier model. Territory still appears particularly hard for AI models. Even with that gain, GPT-6.2 placed 30th against the human standings and scored 14.72% below the case-by-case human reference.

**Does AI win?** No. 30th place.

### 3/14 [AHC011](https://atcoder.jp/contests/ahc011/standings) — [Sliding Tree Puzzle](https://atcoder.jp/contests/ahc011/tasks/ahc011_a)

**Human contest winner** · [nikaj](https://atcoder.jp/users/nikaj?contestType=heuristic) ([competition history](https://atcoder.jp/users/nikaj/history?contestType=heuristic))

Slide tiles into the empty square so their branches connect into a tree. The score rewards building a larger tree and, once it spans every tile, using fewer moves.

GPT-6.2 Astra Max ranked first with self-refine ×16. Across 3,000 private cases, it scored 1.91% above the best earlier model and 0.53% above the case-by-case human reference.

**Does AI win?** Yes (we’ll cover this in more detail in Part 2).

### 4/14 [AHC014](https://atcoder.jp/contests/ahc014/standings) — [RectJoin](https://atcoder.jp/contests/ahc014/tasks/ahc014_a)

**Human contest winner** · [bowwowforeach](https://atcoder.jp/users/bowwowforeach?contestType=heuristic) ([competition history](https://atcoder.jp/users/bowwowforeach/history?contestType=heuristic))

Add points to a grid by completing rectangles with three already marked corners. Rectangles can be axis-aligned or tilted at 45 degrees, and points farther from the center are worth more.

GPT-6.2 Astra Max led the AI entries with self-refine ×16. Across 2,000 private cases, it scored 1.66% above the best earlier model and 4.46% below the case-by-case human reference. It placed fourth against the human standings.

**Does AI win?** No. 4th place.

### 5/14 [AHC017](https://atcoder.jp/contests/ahc017/standings) — [Road Repair](https://atcoder.jp/contests/ahc017/tasks/ahc017_a)

**Human contest winner** · [bowwowforeach](https://atcoder.jp/users/bowwowforeach?contestType=heuristic) ([competition history](https://atcoder.jp/users/bowwowforeach/history?contestType=heuristic))

Schedule each road for a one-day closure while respecting the daily repair limit. The goal is to minimize how much the closures lengthen shortest routes across the city.

GPT-6.2 Astra Max ranked first with self-refine ×16. Across 2,000 private cases, it scored 2.48% above the best earlier model and 1.41% above the case-by-case human reference.

**Shared approach.** Both solvers start with a greedy schedule. They estimate detour costs from a sample of vertices and update only the affected parts of the shortest-path trees when a road opens or closes.

**Novel idea.** GPT-6.2 estimates how pairs of closures interact, then uses those estimates to find promising exchanges of road bundles across a cycle of days. Each day can free capacity as it receives new repairs, so the solver can make an improving exchange even when the individual moves would exceed the daily limit. It checks promising late exchanges using exact all-pairs distances.

**Does AI win?** Yes.

### 6/14 [AHC019](https://atcoder.jp/contests/ahc019/standings) — [Silhouette Block Puzzle Creation](https://atcoder.jp/contests/ahc019/tasks/ahc019_a)

**Human contest winner** · [nikaj](https://atcoder.jp/users/nikaj?contestType=heuristic) ([competition history](https://atcoder.jp/users/nikaj/history?contestType=heuristic))

Design a set of connected blocks made of unit cubes that can be rearranged to match two sets of front and side silhouettes. The score rewards using large blocks in both assemblies and penalizes the volume of blocks used in only one.

GPT-6.2 Astra Max led the AI entries with self-refine ×16. Across 2,000 private cases, it scored 9.66% above the best earlier model and 3.53% below the case-by-case human reference. It ranked first against individual human submissions.

The human reference takes the best human result on each case, regardless of who submitted it. Against that reference, GPT-6.2 won 35.4% of cases, tied 25.6%, and lost 39%. On the leaderboard’s relative scoring scale, its losses cost more than twice what its wins gained.

**Does AI win?** Partly. 1st against individual human submissions. The case-by-case human reference scored higher (we’ll cover this in more detail in Part 2).

### 7/14 [AHC026](https://atcoder.jp/contests/ahc026/standings) — [Stack of Boxes](https://atcoder.jp/contests/ahc026/tasks/ahc026_a)

**Human contest winner** · [hitonanode](https://atcoder.jp/users/hitonanode?contestType=heuristic) ([competition history](https://atcoder.jp/users/hitonanode/history?contestType=heuristic))

Remove 200 boxes from ten stacks in numerical order. To uncover the next box, you can move a group from the top of one stack to another. Moving a group costs one plus the number of boxes moved.

This four-hour contest was the last short contest that AI had yet to win in our pre-GPT-6.2 results.

On ALE-Bench, GPT-6.2 Astra Max ranked first with self-refine ×16. Across 150 private cases, it scored 1.109% above the best pre-GPT-6.2 model.

On AtCoder’s official tests, GPT-6.2 scored 0.564% above the best post-contest human solution, reducing the score penalty for moving boxes by 11.70%. The supplied post-contest implementation is based on a hand-written solution and credits GPT-5.6 Sol with implementation optimizations.

**Shared approach.** Both solvers use beam search and exploit descending runs of boxes that can move together. The post-contest solver searches over which stack to presort next and uses assignment to find good destinations for the boxes it moves.

**Novel idea.** GPT-6.2 also improves complete move sequences. It removes selected boxes or groups from a plan and uses dynamic programming to place them back, sometimes letting them ride moves the plan already makes. It can also search with extra temporary stacks, then reroute boxes to turn that plan into a legal ten-stack solution.

**Does AI win?** Yes.

### 8/14 [AHC027](https://atcoder.jp/contests/ahc027/standings) — [Recurring Cleaning Route](https://atcoder.jp/contests/ahc027/tasks/ahc027_a)

**Human contest winner** · [cuthbert](https://atcoder.jp/users/cuthbert?contestType=heuristic) ([competition history](https://atcoder.jp/users/cuthbert/history?contestType=heuristic))

Plan a repeating route for a robot that cleans every cell in a grid with walls and returns to its starting point. Dirt builds up at different rates across cells, so the goal is to keep the long-run average amount of dirt as low as possible.

GPT-6.2 Astra Max ranked first with self-refine ×16. Across 2,000 private cases, it scored 2.61% above the best pre-GPT-6.2 model and 0.176% above the case-by-case human reference.

**Shared approach.** Both solvers visit cells that accumulate dirt quickly more often and use simulated annealing to refine a repeating route. The stronger post-contest human solver still changes one contiguous segment per move.

**Likely source of improvement.** GPT-6.2 searches at two scales. It first uses a cheap score estimate to reorder, repeat, or remove whole blocks of a route. It then works on the expanded route, using the exact score to evaluate changes such as moving a detour to a better point in the cycle. This lets it reconsider when entire areas get cleaned. On 12 locally generated cases, GPT-6.2’s routes left 4.38% less dirt on average than the stronger post-contest solver’s routes.

**Does AI win?** Yes.

### 9/14 [AHC030](https://atcoder.jp/contests/ahc030/standings) — [Polyomino Mining](https://atcoder.jp/contests/ahc030/tasks/ahc030_a)

**Human contest winner** · [terry_u16](https://atcoder.jp/users/terry_u16?contestType=heuristic) ([competition history](https://atcoder.jp/users/terry_u16/history?contestType=heuristic))

Find every grid cell containing oil. The shapes of the oil fields are known, but their locations are hidden. Digging one cell gives an exact answer, while surveying several cells costs less and gives a noisy total.

GPT-6.2 Astra Max led the AI entries with self-refine ×2. Across 3,000 private cases, it scored 18.78% above the best pre-GPT-6.2 model and ranked first against individual submissions from the original contest in ALE-Bench.

The problem’s writer, wata, had a post-contest solution that substantially outperformed every original contest submission.

**Does AI win?** Partly. 1st against the original contest submissions. Wata’s post-contest solution scored higher.

### 10/14 [AHC031](https://atcoder.jp/contests/ahc031/standings) — [Event Hall](https://atcoder.jp/contests/ahc031/tasks/ahc031_a)

**Human contest winner** · [saharan](https://atcoder.jp/users/saharan?contestType=heuristic) ([competition history](https://atcoder.jp/users/saharan/history?contestType=heuristic))

Assign non-overlapping rectangles to each day’s bookings in a 1,000 × 1,000 event hall. The score penalizes space shortfalls and the total length of partitions added or removed between consecutive days.

GPT-6.2 Astra Max led the AI entries with self-refine ×16. Across 2,000 private cases, it scored 44.05% above the best pre-GPT-6.2 model and 21.95% below the case-by-case human reference.

**Does AI win?** No. 3rd place.

### 11/14 [AHC033](https://atcoder.jp/contests/ahc033/standings) — [Container Handling with Cranes](https://atcoder.jp/contests/ahc033/tasks/ahc033_a)

**Human contest winner** · [bowwowforeach](https://atcoder.jp/users/bowwowforeach?contestType=heuristic) ([competition history](https://atcoder.jp/users/bowwowforeach/history?contestType=heuristic))

Coordinate five cranes to move 25 containers across a 5 × 5 grid without collisions. The goal is to dispatch every container through the correct gate in numerical order, using as few turns as possible.

GPT-6.2 Astra Max led the AI entries with self-refine ×4. Across 2,000 private cases, it scored 6.49% above the best pre-GPT-6.2 model and 1.45% below the case-by-case human reference.

**Does AI win?** No. 4th place.

### 12/14 [AHC038](https://atcoder.jp/contests/ahc038/standings) — [Tree Robot Arm](https://atcoder.jp/contests/ahc038/tasks/ahc038_a)

**Human contest winner** · [nikaj](https://atcoder.jp/users/nikaj?contestType=heuristic) ([competition history](https://atcoder.jp/users/nikaj/history?contestType=heuristic))

Design a tree-shaped robot arm and use its fingertips to move takoyaki to designated cells on a grid. The goal is to fill every target cell in as few turns as possible.

GPT-6.2 Astra Max led the AI entries with self-refine ×4. Across 2,000 private cases, it scored 10.47% above the best pre-GPT-6.2 model and 3.96% below the case-by-case human reference.

**Does AI win?** No. 4th place.

### 13/14 [AHC040](https://atcoder.jp/contests/ahc040/standings) — [Packing Uncertain Rectangles](https://atcoder.jp/contests/ahc040/tasks/ahc040_a)

**Human contest winner** · [chokudai](https://atcoder.jp/users/chokudai?contestType=heuristic) ([competition history](https://atcoder.jp/users/chokudai/history?contestType=heuristic))

Pack rectangles whose dimensions are given as noisy measurements. After each attempt, the judge returns noisy measurements of the layout’s width and height. The score rewards a smaller sum of width and height and penalizes leaving rectangles out.

GPT-6.2 Astra Max led the AI entries with self-refine ×16. Across 3,000 private cases, it scored 1.58% above the best pre-GPT-6.2 model.

**Does AI win?** No. 2nd place.

### 14/14 [AHC045](https://atcoder.jp/contests/ahc045/standings) — [Oracle-Guided Road Network Planning](https://atcoder.jp/contests/ahc045/tasks/ahc045_a)

**Human contest winner** · [nikaj](https://atcoder.jp/users/nikaj?contestType=heuristic) ([competition history](https://atcoder.jp/users/nikaj/history?contestType=heuristic))

Split 800 cities into groups of prescribed sizes and connect each group while minimizing total road length. Each city’s exact location is hidden within a known rectangle. The solver can ask the judge for minimum spanning trees on small subsets of cities, with a limit on the number of queries.

GPT-6.2 Astra Max led the AI entries with self-refine ×16. Across 3,000 private cases, it scored 3.72% above the best pre-GPT-6.2 model.

**Does AI win?** No. 5th place.

---

In Part 2, we’ll review some of these problems in more detail and give our final verdict on GPT-6.2’s performance across all 14.

<!-- For each problem heading, link the contest ID to the official standings and the problem title to the statement. Put the human winner beneath the heading, link the username to the Heuristic tab of their AtCoder profile, and follow it with a competition history link. Report the top AI entry and describe its approach when the submission is available. -->
