# Mastering Simulated Annealing

By [nikaj](https://atcoder.jp/users/nikaj)

## 0. Preface

I started writing this article a long time ago but never managed to publish it. Some of it may be outdated, but this year I came across a few new ideas (including some from AI-generated solutions) and thought the article might still be worth sharing.

## 1. Introduction
Simulated Annealing (SA) is the most powerful method for finding approximate solutions to certain classes of optimization problems. 
It lets you forget about the existence of Genetic Algorithms, different variations of Hill Climbing (HC), Tabu Search and other metaheuristics.

### Prerequisites
This article is intended for readers who already understand the basics of optimization methods and SA. 
If you want to learn the fundamentals, you may want to check out other related articles available online; some of them even come with pretty images and plots, which we won't have here.

### Setting

We want to find the best valid solution to an optimization problem within a runtime limit, denoted by `TL`.
Unless stated otherwise, we assume that lower scores are better; maximization problems can be handled by negating the objective.

I'll be mentioning various previous problems that follow this format from TopCoder Marathon and AtCoder Heuristic Contests.
Previous AtCoder problems are available on the website and can be accessed through `https://atcoder.jp/contests/[contest_id]`, where `contest_id` is `ahc001`, `ahc002`, etc. for regular AHC contests.

### Terminology

- `state` — the internal representation maintained by SA. We start with an initial state and modify it throughout the search.
- `solution` — the final valid output of the process. It often corresponds directly to the best-scoring state encountered, but may require additional processing.
- `change`, `move`, `transition`, `mutation` — a proposed modification of the current state, which may be accepted or rejected. These terms are used interchangeably.
- `score` — the original objective function, evaluated on a valid solution.
- `eval` — the function used to evaluate a state and guide the search. It often matches `score`, but may include additional penalties or preferences.

SA starts from an initial state, which usually corresponds to a valid solution, and repeatedly proposes moves. The acceptance rule uses the change in `eval` and the current temperature to decide whether to accept each move. If accepted, the move is applied (committed); otherwise, the current state is retained.

### When to use SA?

You should usually start with Hill Climbing (HC). Once you notice that HC is no longer making good use of the available time (it gets stuck in a local minimum or rarely improves the best score), it's time to switch to SA.

Sometimes it makes sense to try SA even if HC is making steady progress, since SA may reach better states faster.

### Solution vs State

For simpler problems, the state can have the same representation as the solution, and `eval` can match `score`. When that representation makes useful moves hard to propose, evaluate, or apply, we can choose a different one.

A larger state can retain the full solution along with extra information used during the search. Caching parts of `eval` or storing auxiliary data can make moves cheaper to evaluate or apply, at the cost of keeping that information up to date.

A smaller state can encode only some of the decisions in a solution. A reconstruction step then fills in the remaining decisions. This can make the search faster, but the choice of what to omit affects which solutions the search can produce and how much work reconstruction takes.

Sometimes it makes sense to artificially restrict the search space to simplify the state representation and transitions. Even if this excludes some potentially strong states, the benefits of simplification may outweigh the drawbacks.

For example, in ahc012, we had to cut a cake with strawberries into pieces using straight lines. To avoid dealing with complex geometry, we could restrict ourselves to a grid-like pattern of cuts, allowing the vertical lines to be tilted. Interestingly, this simplification was sufficient to achieve a perfect score, which rarely happens in optimization problems.

We can also run SA at two scales. First, search a smaller state using moves that change large parts of the solution, with a cheap estimate of the score if needed. Then expand the best state found and continue annealing with smaller moves and the full score. The first stage explores broad changes quickly, and the second refines the details.

## 2. Details

### Temperature Cooling Schedule

The standard way to manage temperature is an exponential schedule: 

$$TEMP = T2 \times \left( \frac{T1}{T2} \right)^r$$

Here, `r` is the fraction of the runtime budget already used (it is `0.0` at the start, `1.0` at the end). We choose T2 (initial, hot temperature) and T1 (final, cold temperature), T2 > T1 > 0. Let $`\delta = \text{eval}_{new} - \text{eval}_{current}`$. If $\delta \leq 0$, the move is always accepted. Otherwise, it is accepted with probability $e^{-\delta/\text{TEMP}}$.

I prefer a linear temperature schedule for its simplicity:

`TEMP = r * T1 + (1 - r) * T2`

It allows choosing `T1 = 0` (without worrying about division by `0`), which reduces the parameter count from 2 to 1.
Additionally, if we pick `T2 = 0`, the algorithm reduces to hill climbing.
This means that we can smoothly transition from HC to SA, making initial parameter tuning trivial compared to the exponential version.

Above we described two of the most common temperature cooling schedules, although any monotonically decreasing function (logarithmic, polynomial, etc.) is allowed.
I've heard of constant or even increasing schedules performing well on some problems, but that should no longer qualify as SA.

The parameters are chosen empirically. In my experience, well-tuned runs often accept around 5–10% of all proposed moves.
This proportion can be much higher, even close to 100%, when many moves leave `eval` unchanged.
In such cases, we should separately track the fraction of proposed worsening moves that are accepted.

### Selection of Changes

All else being equal, cheaper move generation, evaluation, and execution allow more iterations within the time limit, which usually improves solution quality. The time per iteration can be estimated as:

$$\text{IterationTime} \approx \text{SearchTime} + \text{EvalTime} + \text{AcceptanceRate} \times \text{UpdateTime}$$

where:
- $\text{SearchTime}$ is the average time needed to find a change,
- $\text{EvalTime}$ is the average time needed to evaluate a change,
- $\text{UpdateTime}$ is the average time to apply an accepted change,
- $\text{AcceptanceRate}$ is the fraction of proposed changes that are accepted.

This estimate assumes that changes can be evaluated before they are applied. If evaluation requires temporarily applying and undoing a change, that work must also be included in the timing estimate.

Ideally, all three time components are $O(1)$. When this is not possible, we should strive for balance between them.

A move can be cheap to evaluate even when applying it is expensive. If a move changes only a few terms in `eval`, we can compute the difference from those terms and update the state only if we accept the move. Similarly, if checking the validity of a move is expensive and independent of its evaluation, we can postpone this check until the move passes the acceptance test.

When one simple change is not enough to change the state meaningfully, several different types of changes or more complex changes may be needed. The main goal should be to make each state reachable from every other. In general, the simpler the set of allowed changes that achieves this, the better.

Sometimes we can easily tell that a state is suboptimal just by looking at a small part of it. It may be tempting to restrict the allowed transitions to avoid creating such states. However, this can be counterproductive, as restricting the freedom of movement may have much more significant drawbacks. After all, almost every state encountered during SA will be suboptimal in one way or another.

When several types of changes are allowed, one of them is chosen randomly, usually with weighted sampling, taking into account their usefulness and complexity.

We can also bias sampling within a move type toward proposals that are more likely to improve the state. More complex moves are worth adding if they improve the final solution enough to justify their computational cost. This is particularly useful when several elements of the state are strongly related to each other. Changing any one of them individually may significantly worsen `eval`, while changing them simultaneously may actually improve it.

## 3. Speed Matters

SA scales well. Faster code means more iterations, which translates to better solutions, which is more significant at first, but after a few million iterations and getting close to optimal, increasing the iteration count will have diminishing effect. By artificially increasing the number of iterations during local testing, we can estimate how much we might gain from speeding up the implementation. All things being equal, we want the implementation to be as optimized as possible. 

### Algorithms and Data Structures
The most significant impact comes from efficient, asymptotically fast algorithms and data structures.

When implementing the initial prototype, it's fine to go for the simplest options but eventually you want to upgrade all the critical code paths.

Consider avoiding heavy use of libraries (like the STL). In certain scenarios, you may be able to drop some $\log$ factors by using bitwise operations instead of arrays or implementing your own custom data structures that only have a subset of the features of an all-purpose container.

When evaluating expensive transitions, use early pruning. Stop as soon as the transition cost is guaranteed to exceed a predetermined threshold.

### Optimizing the Code
When other resources are exhausted, speeding up the code at a low level will yield some benefits. 

There are several types of such optimizations: achieving better cache locality, certain compiler options, SIMD/SSE/AVX and so on. However, there are more specific situations as well.

Typically, changes are chosen randomly, for example:

```cpp
i = Random(1, n);
a[i] = Random(1, m);
```

If the evaluation and implementation of changes are very fast, this may be one of the slower parts of the code. Obviously, we can speed up the random number generator, but sometimes it is possible to deterministically choose some parameters without losing quality:

```cpp
i = i < n ? i + 1 : 1;
a[i] = Random(1, m);
```

Such an approach, in addition to speeding up the code, sometimes has positive side effects by having deterministic order over random one.

When the slow part of the code is calculating the exponential function, we can rewrite the acceptance test. Here, `Random(0,1)` returns a value strictly between 0 and 1.

```cpp
Random(0,1) < exp(-delta / TEMP)
log(Random(0,1)) < -delta / TEMP
delta <= 0 || delta < -log(Random(0,1)) * TEMP
```

If we consider the possible values of Random(0,1) as only a few thousand/million specific numbers, we can calculate log(Random(0,1)) once and store it in an array, so that we do not have to recalculate it again.

Since temperature and SA completion depend on measuring time, which can be an expensive operation, we could speed up by not computing time each time, instead doing it periodically.
Example:

```cpp
for (int iter = 0; ; iter++) {
	if (iter % 1024 == 0) {
		double t = Elapsed();
		if (t > TL) break;
		UpdateTemperature(t);
	}
	TryTransition();
}
```
Another way to achieve this is to use an outer loop.
```cpp
while (1) {
	double t = Elapsed();
	if (t > TL) break;
	UpdateTemperature(t);
	for (int iter = 0; iter < 1024; iter++) {
		TryTransition();
	}
}
```

## 4. Advanced Topics

When SA doesn't quite work or you just want to get the absolute most out of it, some less obvious tricks might be required.

### Initial Solution

When SA perfectly suits the problem, the choice of the initial state is unimportant because it will be able to approach the optimum from any state. 

In less ideal cases, there may be a significant dependence on the initial state. In such cases, we can use a greedy or problem-specific algorithm to select the initial state. 

### Restarts

Usually we want to use all the available time for a single SA run with perfect transitions and a perfect temperature schedule and hope it reaches the optimum. But sometimes (for example, when the state graph is disconnected) it makes sense to restart SA several times, either from scratch or from some of the previous states. We can make `k` runs and allocate `TL / k` time to each. In such cases, the probability that the solution gets stuck at one local extremum is reduced, although this is at the expense of the quality of individual runs.

Different runs can have different starting states and sets of parameters. Even with exactly the same starting conditions, multiple runs can be beneficial due to the random nature of SA.

When performing multiple runs, we can adjust the initial and final temperatures between runs to keep the acceptance rate close to the desired value.

### Parallel SA

The successive halving method can be used to make multiple runs more efficient.

Start a fixed number of SA instances and run them in parallel.

From time to time, according to halving schedule stop and check current scores of all the running instances and remove the worst ones.

This saves us from wasting time on bad starts when the result depends heavily on the initial state.

### Iterative SA

When the temperature depends on elapsed time, the same code can behave differently from one run to the next. We can fix the number of iterations and calculate the temperature from the current iteration index. This eliminates the variability caused by time measurement. Using a fixed random seed as well makes the search reproducible, assuming deterministic execution.

This is of little use in the final solution, but may help during testing. It is also useful when we test various parameters or methods and do not want their effect on the time spent to change the result too much.

### Flexible Acceptance Function

When looking at different types of transitions, some may produce more changes in state than others, or more desirable changes. At such times, some types of changes may be more likely to be allowed. For example, if a change affects `k` cells, the temperature used can be multiplied by `k` and such a change will be relatively easy.

### Finding More Transitions
Sometimes finding a transition is much faster than evaluating it or making a change. If just making the change is slow, then it makes sense to consider several transitions and apply the acceptance rule only to the best candidate. If the change estimate is slow, sometimes it is still possible to estimate several changes simultaneously using their locality, i.e., from one change estimate to the next one can be counted incrementally by taking into account the difference between the changes themselves.

For example, if we move the interval `[i, j]` to another location, it takes $O(j-i)$ to compute the evaluation. We can consider `[i-1, j]`, which will take an additional $O(1)$, and thus we can consider more transitions in less time.

One way to create a transition is to destroy a random part of the state and then rebuild it to obtain a valid state, using a greedy algorithm or an exact method like dynamic programming if it is fast enough.

### Flexible Evaluation Function

States with similar scores can leave very different options for future moves. Early in the search, we can favor states that leave more room to maneuver by giving them a larger `bonus`. Since lower `eval` is better, we subtract this bonus, with a weight that decreases as the run progresses:

```cpp
delta = (new_score - score) - (new_bonus - bonus) * (1 - r);
```

As `r` approaches 1, the bonus fades out and `eval` approaches `score`. The weight can decrease to zero on a nonlinear schedule as well.

We can also temporarily explore states that violate constraints. To evaluate these states, define a base cost that matches `score` on valid states and a penalty that measures the violations. The change in `eval` is then:

```cpp
delta = (new_cost - cost) + (new_penalty - penalty) * c;
```

Increasing `c` over time makes violations more costly as the run progresses. To guarantee a valid result, start with a valid solution and keep the best valid solution found according to `score`.

### Creative Ways to Use SA
Sometimes SA allows creative, clever approaches that don't generalize to other problems.

One example of this was demonstrated in ahc027 on AtCoder.

The state in that problem could be represented as a circular list, stored in an array (the last element was followed by the first one) with various prefix information stored for each element for fast evaluation.

To attempt a change, one had to modify a random segment of the list. If the change was accepted, all the following elements would need to be updated, which would require $O(n)$ operations.

The top solution used a brilliant trick. It only ever modified the last few elements, reducing the update time to $O(1)$. To keep trying transitions in different parts of the list, it would periodically shift the starting position of the circular array by one element, which could be done in $O(1)$.

### Improving Weak Regions

The final state of an SA run is usually good, but an earlier state may have scored better. We should keep the best valid state encountered during the run. Since SA optimizes the state as a whole, even the best state can have weaker regions. There are several ways to improve those regions, during or after the run.

#### Local SA

After SA finishes, small local improvements can still be made using a greedy algorithm, dynamic programming, HC, or local SA. With local SA, we choose a small region, run SA on it while keeping the rest of the state fixed, and keep the best valid result. We can repeat this with different regions.

At the time, I hadn't seen anyone use SA this way in a programming competition. This idea helped me win my first-ever TopCoder Marathon Match (KnightsAttacks) and soon afterward another one (CrystalLighting). Both were grid-based problems, where this approach feels particularly natural.

For example, if the solution is a 25×25 grid, we can choose 5×5 subgrids at random and run SA on them with fewer iterations and a slightly modified cooling schedule.

#### Reinforcement-based SA

I discovered this idea when looking at top solutions to ahc002 and ahc006 on AtCoder.

This works well in SA problems where the state is a subset of a set of elements.

Whenever a new state beats the best score so far, we reinforce its elements by giving them more weight. If those elements are later removed from the state, we can use their weights to propose moves that add them back more often, make those moves more likely to be accepted, or both.

We can also give more weight to move types that have recently improved the best score, so they are tried more often.

#### Post-SA Merge

During SA, save some of the best states encountered. At the end, try to mix them by picking the best parts from different states and merging them into a single state. Since the parts can affect each other, check that the merged state is valid and evaluate its full score. Keep it if it improves on the best state found during SA.

We can also do this during SA. Save useful parts from earlier states and try using them to rebuild part of the current state, then accept or reject the result as a normal SA move.

For example, in ahc019, an AI-generated solution collected useful 3D blocks from previously encountered solutions. During SA, it would remove several blocks from the current solution and use a limited DFS to find a compatible combination of previously collected blocks to replace them.
