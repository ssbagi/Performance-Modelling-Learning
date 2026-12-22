# Week 1 — C++ Cache Model

A runnable skeleton for the first exercise in the Performance Modelling
Starter Pack. It already works; your job is to interrogate it, explain
what it shows, and extend it.

## Run it

```sh
make run
```

No `make`? This is equivalent:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -o cache_model main.cpp
./cache_model
```

## What it models

- A synthetic trace: 200,000 accesses, 80% to a 64 KiB working set,
  20% streaming. Fixed seed, so every run is identical and sweeps are
  comparable.
- Set-associative caches from 16 KiB to 1 MiB, 1-way and 4-way,
  64 B lines, LRU replacement.
- Per configuration: hit rate, miss rate, compulsory misses
  (first touch of each line), AMAT, and miss-bandwidth demand.

Key equations, from the starter pack:

```
AMAT = hit time + miss rate x miss penalty
miss BW demand = misses x line size / (accesses x AMAT / frequency)
```

## Do these, in order

1. **Find the knee.** Plot or eyeball hit rate vs cache size. Where does
   it flatten, and how does that relate to the 64 KiB working set?
2. **Explain associativity.** At the same size, where does 4-way help
   and where does it surprisingly hurt? Which misses change:
   compulsory, capacity, or conflict? (Hint: think about how the
   streaming accesses interact with the working set in each geometry.)
3. **Write the sentence.** "Beyond ___ KiB, cache size stops mattering
   for this workload because ___." That sentence is the deliverable.
4. **Break your own assumptions.** Change one parameter at a time in
   `Params` (working-set size, streaming share, miss penalty) and
   predict the result *before* running. Prediction, then evidence —
   that loop is the whole job.

## Day 2 questions

Predict first, with no run:

1. Change the working-set size from 64 KiB to 256 KiB. Where will the
   knee move, and approximately how does it relate to the working-set
   size?
2. At exactly 256 KiB, does 4-way still lose to direct-mapped?
3. Change `working_set_share` from 0.80 to 0.50. How should the
   streaming contribution change?
4. At 1 MiB, what hit-rate ceiling do you expect? Streaming steps 8 B
   through 64 B lines: do not assume the streaming portion contributes
   0% hits (or a 50% overall ceiling) without accounting for line
   reuse.

After predicting, run the sweep and compare the evidence. Then explain
the capacity, conflict, and spatial-locality effects separately.

## Extension TODOs (marked in the code)

- Count evictions; add writes and dirty writebacks, and include that
  traffic in the bandwidth demand.
- Read a real address trace from a file instead of the synthetic one.
- Add an L2: L1 miss penalty becomes the L2 AMAT (recursive AMAT).
- Sweep line size (32 / 64 / 128 B) and explain the trade-off between
  spatial locality and wasted bandwidth.

## Sanity checks to run on your own output

- Misses can never drop below compulsory misses.
- Hit rate should improve or hold as cache grows (small non-monotonic
  wiggles can happen with set mapping — if you see one, explain it).
- Check the bandwidth demand against Little's Law: at your miss
  latency, how many outstanding misses would that bandwidth require?
