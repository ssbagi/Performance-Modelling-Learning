# Sunday Answers

## 1. If streaming accesses are turned off (`working_set_share = 1.00`), does the 4-way penalty at 64 KiB survive?

No. With 100% of accesses directed to the 64 KiB working set, the 64 KiB
cache behaves like a nearly perfect cache for this workload: both 1-way
and 4-way reach 99.49% hit rate and 0.51% miss rate. Their AMAT is also
the same at 1.51 cycles. The 4-way penalty seen in the mixed 80/20 trace
does not survive because there is no 20% streaming traffic repeatedly
interacting with the working-set mapping.

At 64 KiB and larger, the 1-way and 4-way results are the same: 99.49%
hit rate, 0.51% miss rate, and 1.51-cycle AMAT. Smaller caches remain
capacity-limited (24.89%/24.93% hit rate at 16 KiB and 49.75%/49.65% at
32 KiB).

## 2. If associativity is increased further to 2-way, 4-way, and 8-way at 64 KiB, does the hit rate improve?

At 64 KiB in the 80% working-set / 20% streaming trace, the measured hit
rate does not improve with associativity; it decreases:

- 1-way: 94.38%
- 2-way: 93.22%
- 4-way: 91.79%
- 8-way: 90.59%

At this particular cache size and geometry, higher associativity is not
automatically better. Increasing ways changes the set mapping and can
make streaming/working-set interference worse, producing more misses
and a higher AMAT (6.62, 7.78, 9.21, and 10.41 cycles respectively).

Once the cache reaches 128 KiB or more in this 80/20 trace, 2-way, 4-way,
and 8-way all show 96.98% hit rate and 3.02% misses, while 1-way reaches
95.46% at 128 KiB and approaches the same range at larger capacities.
Thus, the 2-way-and-up configurations are saturated at 128 KiB and larger
with respect to this working-set result, but that is separate from the
64 KiB associativity penalty.
