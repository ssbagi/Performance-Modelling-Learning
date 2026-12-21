# Sunday 10-minute lab: why did 4-way lose at 64 KiB?

Yesterday's puzzle: at 64 KiB, direct-mapped hit **94.38%** but 4-way
only **91.79%** — yet at 128 KiB, 4-way wins (96.98% vs 95.46%).
Associativity is supposed to help. So what breaks at exactly 64 KiB?

## Predict first (2 minutes, no running code)

1. If you turn the streaming accesses off (`working_set_share = 1.00`),
   does the 4-way penalty at 64 KiB survive?
2. If you go further — 2-way, then 8-way at 64 KiB — does hit rate
   get better or worse?

Write your guesses down. Then check them below.

## What actually happens (verified runs, same seed)

64 KiB cache, hit rate by associativity and streaming share:

| Working-set share | 1-way | 2-way | 4-way | 8-way |
|---|---|---|---|---|
| 100% (no streaming) | 99.49% | 99.49% | 99.49% | 99.49% |
| 95% | 98.09% | 97.86% | 97.49% | 97.11% |
| 80% (original) | 94.38% | 93.22% | 91.79% | 90.59% |

And at 128 KiB with the original 80% mix, the ranking flips:
1-way 95.46%, 2/4/8-way all 96.98%.

To reproduce: in `main.cpp`, change `working_set_share` in `Params`,
and extend the associativity list in `main()` to `{1, 2, 4, 8}`.

## The explanation

At 64 KiB, the cache is *exactly* the size of the working set, so
every set is completely full of working-set lines: 1 per set
direct-mapped, 4 per set at 4-way, 8 per set at 8-way. There is no
slack anywhere.

Now a streaming line arrives. It will barely be reused, but the model
allocates it like any other line, evicting a working-set line.

- **Direct-mapped:** the damage is one-for-one and ends immediately.
  When the evicted working-set line is next touched, it reloads and
  evicts the streaming line — the only way in the set. One stream
  insertion costs roughly one extra miss.
- **4-way / 8-way:** the streaming line sits in one way while the
  set's 4 (or 8) working-set lines now compete for the remaining
  3 (or 7) ways. Under LRU they keep evicting each other — each
  reload throws out the least-recently-used line, which is another
  working-set line that will be needed soon. The streaming line
  meanwhile gets refreshed by its remaining sequential accesses, so
  it survives and keeps the set over-subscribed. One stream insertion
  can cause a *chain* of working-set misses. Higher associativity =
  more lines per set caught in the thrash = worse.

At 128 KiB there is slack — twice the working set — so streaming
lines land in spare ways, nobody thrashes, and associativity's real
benefit (absorbing conflict misses) shows up instead.

## The modelling lesson

"More associativity is better" is not a law; it depends on whether
the cache has slack over the working set and on how
low-reuse data is treated. This is why real designs use streaming
bypass / no-allocate hints and insertion policies that place
suspected streaming lines at the LRU position instead of MRU —
they stop one-use data from evicting lines with a future.

## Your turn

One sentence, in your own words: why does the penalty vanish both
when streaming stops *and* when the cache doubles? If you can say
that cleanly, you own this concept.
