# Week 1: Cache Model Answers

## Original answers

1. The knee of the hit-rate curve is like from 16KiB to 128KiB. We are improving the hit rate very significantly from 36.57 to 95.46 for 1 way and 36.75 to 96.98

2. Why does 4-way help (or not) at the same size?  ------------> Yes the 4 way helps there are numerous cache line availble for the repplacement and making an entry okay.

3. Finish this sentence: "Beyond 128 KiB, cache size stops mattering for this workload because it is saturated and streaming pattern is same. Most of them are hit to the same cache line"

## Detailed explanation

### 1. Where is the knee of the hit-rate curve, and why there?

The substantial improvement occurs as cache capacity moves from 16 KiB
toward 128 KiB. The workload spends 80% of accesses in a 64 KiB working
set, so caches near or above that working-set size can retain many of the
addresses used repeatedly. The reported 1-way hit rate rises from about
36.57% to 95.46%, while the 4-way result rises from about 36.75% to
96.98%. The curve's knee is especially close to the 64-128 KiB range
because the working set fits increasingly well there.

The curve can continue to change slightly at larger sizes because of set
mapping, associativity, and the streaming portion of the trace. It is
most useful to look for the range where it first approaches saturation
and then gains little from additional capacity, rather than treating the
largest tested size as the exact knee.

### 2. Why does 4-way help (or not) at the same size?

At the same total cache size, 4-way associativity has fewer sets than
1-way but four lines per set instead of one. This can reduce conflict
misses when several frequently used addresses compete for the same set:
the cache can keep more of those addresses resident before an eviction.

The streaming portion can interact differently with each geometry. Streaming
addresses may map into sets containing working-set addresses and evict useful
lines, or may have little effect if the data mostly misses. Consequently,
4-way associativity can improve the hit rate in one range while providing
little benefit or even producing non-monotonic/surprising results in
another. It should not be described only as "more cache lines": at the
same capacity it has the same total line count, but distributes the lines
over fewer sets with more ways per set.

### 3. Detailed version of the sentence

The original sentence's main idea is that, once capacity is large enough
to hold or nearly hold the working set, additional cache capacity brings
diminishing returns. The streaming accesses should not be described as
"most of them are hit to the same cache line" unless that is the measured
behavior; in this workload they are typically a low-locality stream and
are more likely to miss than repeatedly hit the same line.

A more precise version is:

"Beyond 128 KiB, cache size stops mattering for this workload because the
64 KiB working-set data is largely resident and the remaining hit-rate
gains are small, while the low-locality streaming accesses continue to
have little reuse."
