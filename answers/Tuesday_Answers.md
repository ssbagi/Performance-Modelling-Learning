# Tuesday — Day 2 Answers

## My answers

### Working set: 64 KiB to 256 KiB

The working-set change should move the knee in a normal, gradual way:
the curve will improve and remain dependent on cache size across more
sizes rather than changing abruptly. The 4-way case at exactly 256 KiB
does not lose by a large margin; any loss should be small.

### Working-set share: 80% to 50%

The streaming portion becomes 50%, and 50% of accesses go to the working
set. I noted that hit rate can stay the same when cache size increases
because the 64 B cache line is revisited while the streaming address
steps by 8 B.

At 1 MiB / 1024 KiB, the measured 1-way result was 81.38% hit rate, with
20.21% or 20.72% for 2-way/4-way in my 50% run depending on the run,
and 20.24% miss for 8-way. The hit rate is not identical at every cache
size in this run.

The following 50%/50% sweep was recorded:

| Cache KiB | 1-way hit | 2-way hit | 4-way hit | 8-way hit |
|---:|---:|---:|---:|---:|
| 16 | 44.16% | 44.32% | 44.32% | 44.30% |
| 32 | 44.92% | 45.01% | 45.01% | 45.00% |
| 64 | 46.30% | 46.34% | 46.35% | 46.38% |
| 128 | 49.00% | 49.03% | 49.08% | 49.16% |
| 256 | 54.28% | 54.27% | 54.29% | 54.40% |
| 512 | 64.14% | 63.99% | 63.91% | 64.13% |
| 1024 | 81.38% | 79.79% | 79.28% | 79.76% |

## Corrections / clarification

- The streaming steps are 8 B through 64 B lines. Each line contains
  eight 8 B addresses, so a perfectly sequential stream can have one line
  fill miss followed by seven hits **for that line**, or roughly 87.5%
  hit rate for streaming in an ideal, reusable-line model.
- That does **not** make the overall hit-rate ceiling 50%. If 50% of
  accesses are to a perfectly resident working set and the streaming
  component is 87.5% hit, the ideal ceiling is:
  `50% + 50% * 87.5% = 93.75%`.
- 93.75% is an upper-style spatial-locality estimate, not a guarantee.
  The one-MiB working set, streaming traffic, conflicts, capacity, and
  evictions can reduce the measured result.
- In the recorded 50%/50% sweep, hit rate clearly changes as cache size
  grows; it is not unchanged across the sweep.
- The run's 1 MiB 1-way hit rate of 81.38% is evidence for the modeled
  workload and cache geometry, not a ceiling of 50%.
