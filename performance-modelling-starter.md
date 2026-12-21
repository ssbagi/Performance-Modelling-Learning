# Performance Modelling Starter Pack
### For an ASIC engineer moving into C++ / SystemC / gem5 modelling

Your ASIC background is not baggage here — it is your edge. You already know what hardware can realistically do. Performance modelling adds one new question on top:

> **Where does time go, and which design choice moves it most?**

## 1. The three kinds of model you mentioned

| Model | Best for | Timing view | Typical question |
|---|---|---|---|
| **Analytic C++ model** | Fast sweeps, first-order estimates | Equations, queues, counters | "Roughly how much bandwidth / latency do we need?" |
| **SystemC TLM** | SoC blocks, interconnect, DMA, accelerators | Loosely-timed or approximately-timed transactions | "Who contends with whom, and who stalls?" |
| **gem5** | CPU, caches, memory hierarchy | Detailed, event-driven timing | "What is the CPI, and which stall dominates?" |

Rule of thumb: **start analytic, prove the bottleneck, then add detail only where it changes the decision.**

## 2. The equations that do most of the work

**Execution time**
```
Time = Instruction Count x CPI / Frequency
```

**CPI stack** — split CPI into causes, never report one naked number:
```
CPI = base CPI + branch stalls + I-cache stalls + D-cache stalls + other stalls
```

**Average Memory Access Time**
```
AMAT = hit time + miss rate x miss penalty
```
For multiple levels, apply it recursively: L1 miss penalty includes the L2 access, and so on.

**Bandwidth needed**
```
Bandwidth = bytes transferred / time available
```
Always check both directions: can the producer supply it, and can the consumer / memory sustain it?

**Little's Law** — the single most useful sanity check in modelling:
```
Concurrency (outstanding requests) = Throughput x Latency
```
If you need 16 GB/s at 100 ns latency, you need about 1,600 bytes in flight. If the design only allows 8 outstanding 64 B requests (512 B), it cannot reach that bandwidth — no matter what the peak spec says.

**Utilisation and queues**
```
Utilisation rho = arrival rate / service rate
```
As rho approaches 1, queueing delay does not grow gently — it explodes. A link at 70% average utilisation can still have terrible tail latency under bursts.

**Amdahl's Law**
```
Speedup = 1 / ((1 - p) + p / s)
```
where `p` is the fraction improved and `s` is how much faster that part gets. It tells you when to stop optimising one block and go find the next bottleneck.

**Roofline thinking**
```
Attainable performance = min(compute peak, bandwidth x arithmetic intensity)
```
Arithmetic intensity = operations per byte moved. Low intensity means you are memory-bound, and more compute will not help.

## 3. A bottleneck hunt, in order

1. **State the question** before building anything. "Is DDR bandwidth or NoC contention limiting this workload?"
2. **Estimate analytically first.** Ten minutes with the equations above often finds the answer — or tells you what to model.
3. **Measure stalls, not just totals.** Cycles, CPI components, cache misses by level, queue occupancy, link utilisation, tail (p95/p99) latency.
4. **Sweep one parameter at a time**, then check sensitivity: if doubling cache size changes runtime by 1%, cache size is not your problem.
5. **Sanity-check with Little's Law and bandwidth ceilings.** Models lie; conservation laws do not.
6. **Report as a decision:** hypothesis → evidence → recommendation → what would change the conclusion.

## 4. A four-week starter sprint

Adjust the pace to your schedule; keep the order.

**Week 1 — Metrics + analytic C++**
Build a small C++ cache model: configurable size, associativity, line size, LRU replacement, fed by an address trace you generate. Output hit rate, AMAT, and effective bandwidth. Validate: hit rate should improve (or hold) as cache grows; compulsory misses should match the number of unique lines first touched.

**Week 2 — SystemC TLM**
Model two initiators (e.g. CPU + DMA) talking through a simple interconnect to one memory target with a fixed service time. Add a queue at the target. Sweep DMA burst size and watch CPU latency — this is contention, the heart of SoC performance work.

**Week 3 — gem5**
Run a simple workload, read the stats file, and build the CPI stack yourself from the counters. Then sweep L2 size or memory latency and explain the change using AMAT and Little's Law, not just "it got faster."

**Week 4 — One end-to-end study**
Pick a scenario (e.g. an accelerator streaming from DDR while the CPU runs a control task). Write a one-page report: question, model choice and why, sweep results, bottleneck, recommendation. That page is the actual job.

## 5. Pitfalls that catch ASIC engineers first

- **Modelling detail before the question.** Cycle accuracy is expensive; spend it only where the decision needs it.
- **Trusting averages.** Mean latency hides the bursts that stall pipelines. Look at distributions and tails.
- **Confusing latency with bandwidth.** They are linked by concurrency (Little's Law), not interchangeable.
- **Open-loop vs closed-loop traffic.** A generator that fires requests regardless of completions behaves very differently from a CPU that stalls waiting for data.
- **No warmup.** Caches and predictors start cold; discard or account for the warmup phase.
- **Forgetting correlation.** Real traffic is bursty and phase-driven; uniform random traffic flatters every design.

## 6. Your first exercise (start here)

In C++, model a direct-mapped then 4-way set-associative cache over a synthetic trace with locality (e.g. 80% of accesses to a 64 KB working set, 20% streaming).

Deliverables to yourself:
1. Hit rate and AMAT vs cache size (16 KB → 1 MB)
2. The knee of the curve, and why it is there
3. One sentence: "For this workload, beyond ___ KB, cache size stops mattering because ___."

That third sentence is performance modelling. Everything else is tooling.

---
*Learning revenge warrior mode: the goal is not to know every simulator flag. It is to be the person in the room who can say where the time goes — and prove it.*
