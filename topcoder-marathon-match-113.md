# TopCoder Marathon Match 113 Revisited — NumberCreator

In December 2019, I won TopCoder Marathon Match 113. Seven years later, I decided to revisit **NumberCreator**, the problem from that match, to see how GPT-6.3 would solve it.

I still had the original tester, my C++ code and the results of 13 versions of my solution. That meant I could compare the two approaches on the same 1,000 tests I'd used in 2019.

[![TopCoder Marathon Match 113 final standings](images/mm113/standings.jpg)](https://competitiveprogramming.info/topcoder/marathon/round/17778)

Looking back, I'd say TopCoder Marathon Matches around 2019 were generally less competitive than AtCoder Heuristic Contests are today.

## The problem

Start with **19** and **25**. How many operations do you need to make **1,048,575**?

You can add, subtract, multiply or divide any two numbers you already have. You can even use the same number twice. Division rounds toward zero, so `50 / 19` gives you `2`. You keep every result and can reuse it for free.

That was the first example in NumberCreator. In general, you start with two distinct integers from 1 to 999. The target has **4 to 100 decimal digits**. The goal is to use as few operations as possible, with the last one producing the target exactly.

My program took seven steps on that first example. See if you can do it in six.

## My solution

On the first example, [my program](src/mm113/NumberCreator.cpp) found a way to use the identity `1,048,575 = 1,024² − 1 = 1,023 × 1,025`.

```text
   25 +    25 =        50
   19 ×    50 =       950
   50 +   950 =     1,000
   25 + 1,000 =     1,025
   50 /    19 =         2
1,025 −     2 =     1,023
1,023 × 1,025 = 1,048,575
```

For large targets, I worked backwards. I tried to write the target as `q × d + r`, then repeated the process on the smaller number `q`. The hard part was choosing a divisor and a remainder that would be cheap to build. A large remainder I already had could be cheaper than a small one I had to make from scratch.

I kept track of which numbers I would need and [built them together](src/mm113/NumberCreator.cpp#L223) so they could share intermediate results. I ran this search many times, varying the divisors and saving up to 40 promising candidates. For the [last 40% of the search](src/mm113/NumberCreator.cpp#L701), I kept the first few decisions from those candidates and tried different ways to finish.

## How GPT-6.3 solved it

I asked Codex to write the best C++ solution it could.

**Five minutes later, Codex had written a version that beat mine.** I hadn't shared my code or my scores yet. V1 also worked backwards, using a beam search. At each step it kept several promising ways to reduce the target and explored them side by side.

From there, the score kept improving with each new version.

| Version | Elapsed time | Relative score | Main change |
|:--|--:|--:|:--|
| [My solution](src/mm113/NumberCreator.cpp) | — | 84.603% | Randomized backward search |
| **[V1](src/mm113/v01.cpp)** | **5m 00s** | **90.036%** | Backward beam search |
| [V2](src/mm113/v02.cpp) | 9m 14s | 92.894% | Prune duplicates and vary the beam width |
| [V3](src/mm113/v03.cpp) | 16m 27s | 93.893% | Search for useful starting values |
| [V4](src/mm113/v04.cpp) | 22m 07s | 95.986% | Try multipliers and remainders built in two steps |
| [V5](src/mm113/v05.cpp) | 29m 58s | 97.042% | Reorder operations to reuse more values |
| [V6](src/mm113/v06.cpp) | 35m 52s | 97.245% | Speed up lookups for two-step expressions |
| [V7](src/mm113/v07.cpp) | 40m 14s | 97.874% | Try three-step corrections |
| [V8](src/mm113/v08.cpp) | 45m 06s | 97.994% | Keep more candidates in the early rounds |
| [V9](src/mm113/v09.cpp) | 51m 38s | 98.026% | Meet in the middle on small targets |
| [V10](src/mm113/v10.cpp) | 54m 57s | 98.421% | Test more factors cheaply |
| [V11](src/mm113/v11.cpp) | 59m 01s | 98.557% | Look for targets close to perfect powers |
| [V12](src/mm113/v12.cpp) | 1h 08m 12s | 98.655% | Share work across three-step expressions |
| [V13](src/mm113/v13.cpp) | 1h 13m 03s | 98.954% | Replace several operations with one new value |
| [V14](src/mm113/v14.cpp) | 1h 33m 08s | 99.093% | Revisit candidates just behind the best |
| **[V15](src/mm113/v15.cpp)** | **2h 00m 18s** | **99.388%** | Regroup consecutive multiplications and additions |

## What Codex borrowed from my solution

For [V16](src/mm113/v16.cpp), I showed Codex my 2019 solution and asked which ideas it could borrow. It started trying nearby quotients more often. For example, `396 = 23 × 17 + 5`. If you already have 17 and 22, you can use `396 = 22 × 17 + 22` instead and finish in two operations.

Across the 1,000 tests, V16 used 40 fewer operations than V15, raising the score from 99.388% to **99.522%**. It saved 7,414 operations compared with my last run, winning 961 tests and tying the other 39.

## Back to the first puzzle

V1 found a shortcut to **32**. Square it twice and you're one away.

```text
       25 ×    25 =       625
      625 /    19 =        32
       32 ×    32 =     1,024
    1,024 × 1,024 = 1,048,576
       19 /    19 =         1
1,048,576 −     1 = 1,048,575
```
