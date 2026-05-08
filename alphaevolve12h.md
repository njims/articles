# AlphaEvolve and 12-Hour "Breakthrough"

Google DeepMind published another AlphaEvolve article. An AI agent that solves optimization problems? I am interested.

What caught my attention was not the article itself as much as the problem gallery: <https://alphaevolve-examples.web.app/ae/gallery>. It contains detailed logs for 18 problems AlphaEvolve reportedly worked on, with the framing that it was producing scientific breakthroughs.

The first thing that stood out was one of the descriptions:

> A simple experiment to illustrate how AlphaEvolve can be used to help find the construction for the 6th problem of the 2026 International Mathematical Olympiad.

But the 2026 IMO has not happened yet. How could they solve a future problem? It turns out this was probably meant to say 2025. A simple typo, maybe, but also the kind of mistake that basic fact-checking should catch.

Then I opened a random problem called **Optimizing Integer Sets for Sum-Difference Properties**.

An optimization problem being solved with simulated annealing? That is my bread and butter.

The problem itself is reasonable. 

Your goal is to improve a Python function, `find_best_set`, that searches for a finite set of integers, `U`, which maximizes the score given by the formula: `(log|U+U| + log|U-U| - log|U|) / log|U+U|`.

The prompt is slightly funny:

> Your mission, should you choose to accept it, is to find a set of integers that shatters previous records!

Apparently the AI chose to accept the challenge. The goal was clear:

> The current record is approximately 1.528. Your objective is to find a set that scores higher.

The starter solution and some ideas were provided. When I ran the starter solution, it already got a higher score than the stated record. Not a good sign. Another avoidable typo?

I decided to verify it with my own code. First, I tried all subsets of `[0, 15]`. That already found a score of `1.5299`. Then I extended the search to `[0, 17]`. The best score became `1.5394`. Much better.

So yes: it was easy to shatter the previous record.

Time to dig further.

The chart showed that AlphaEvolve found a good solution, call it solution A, after about `0.27` hours. Later, around the 12-hour mark, it found a better solution, call it solution B.

The AI-generated summary said:

> Although the score improvement over the previous iteration is marginal, the strategy shift in this program represents a profound mathematical insight. Instead of treating the set as a 1D collection of integers to be tweaked individually, this program treats the optimal set as a projection of a higher-dimensional structure.

Let's see how marginal the improvement was:

```text
1.5523099961813382
1.5523099961665845
```

That is a gain of:

```text
1.4753753774243705e-11
```

Twelve hours for an improvement of `1e-11` already seems suspicious. But there was a deeper problem: how can a score based only on set cardinalities produce this kind of tiny difference between two supposedly different mathematical constructions?

I decided to solve the problem myself.

I implemented a simple simulated annealing solver in C++, searching over numbers in `[0, 1000]`. C++ makes sense for this kind of optimization problem. If the task is mostly small integer set manipulation, why use Python and give up a large constant factor?

The first version produced a score that looked better than AlphaEvolve's best solution. But when I plugged the set into the provided Python evaluator, it reported:

```text
1.5523099961813382
```

That disagreed with my local score, but matched solution A exactly.

So who was wrong?

I asked AI tools to help inspect the difference. The problem was hiding in the evaluator:

```python
log_U_plus_U = math.log(card_U_plus_U + 1e-9)
```

Why is `1e-9` being added there?

It may look harmless. But if the claimed improvement is only `1e-11`, then this is not harmless at all.

It turns out that this tiny epsilon explains the whole difference.

Consider two solutions with these cardinalities:

```text
small solution:
|U + U| = 105
|U - U| = 183
|U|     = 14

large solution:
|U + U| = 11025
|U - U| = 33489
|U|     = 196
```

These are not random numbers:

```text
11025 = 105^2
33489 = 183^2
196   = 14^2
```

Under the actual mathematical formula, these two scores are identical:

```text
(log A^2 + log B^2 - log C^2) / log A^2
= (2 log A + 2 log B - 2 log C) / (2 log A)
= (log A + log B - log C) / log A
```

But the evaluator does not compute the exact formula. It computes:

```text
log(count + 1e-9)
```

And:

```text
log(A^2 + 1e-9) != 2 log(A + 1e-9)
```

So the epsilon breaks an exact tie. It slightly favors the larger construction, creating the appearance of a tiny improvement.

In other words, the "better" solution is better only under the evaluator's numerical perturbation, not under the stated mathematical objective.

Another typo. Fake research.

The entire "breakthrough" in this example can be found with a basic simulated annealing program running for about one second. The later 12-hour improvement appears to be a numerical artifact caused by the evaluator, not a mathematical improvement.

Who did this reseach anyway? Maybe some intern? No, it says Terence Tao, UCLA.

I have seen AI do impressive work on hard optimization problems before, for example Sakana AI's AHC work: <https://sakana.ai/ahc058/>. I hope the remaining 17 gallery examples are stronger, because this particular one does not impress me much.
