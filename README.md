# Limit Order Book

Price-time priority limit order book in C++ (`limitorder.h`, `order.h`), with tests (`test.cpp`) and a latency benchmark (`bench.cpp`).

## Benchmarks

### v1 baseline: `std::map` + `std::deque`, O(n) cancel (scans the whole book)

Averaged over 18 runs. All values in nanoseconds; ± is the standard deviation across runs.

| op     | count   | p50          | p99        | p99.9        | max             | mean         |
|--------|---------|--------------|------------|--------------|-----------------|--------------|
| add    | 500,120 | 42 ± 0       | 382 ± 43   | 949 ± 262    | 28,989 ± 15,637 | 61.9 ± 1.3   |
| cancel | 499,880 | 14,743 ± 192 | 30,535 ± 88 | 37,359 ± 955 | 83,521 ± 39,071 | 14,967 ± 161 |

**Workload:** 1,000,000 ops generated up front (fixed seed 42), ~50/50 add/cancel. Adds are buys/sells at random, prices at mid ± 50 ticks, quantity 1–100. The mid moves ±1 tick every 1,000 ops. Cancels pick a random previously added id (some are already filled, so `cancel` returns false).

**Setup:** Apple M5, Apple clang 21.0.0, `g++ -std=c++17 -O2 bench.cpp`. Each op is timed individually with `std::chrono::steady_clock`.

**Notes:**
- Cancel is ~350× slower than add at the median. That's the O(n) scan, and it's what the next version targets.
- `steady_clock` on Apple Silicon ticks in steps of ~41.67 ns, so add's p50 of 42 ns is one clock tick, which is the limit of what this clock can resolve. Comparing add speeds will need batched timing.
- `max` varies a lot between runs (OS scheduling, interrupts). Treat it as indicative only.

### v2: `std::map` + `std::list` + `unordered_map<order_id, location>`, hashmap cancel

v1 and v2 run in the same process on the same 1,000,000 ops, averaged over 18 runs (ns, ± = standard deviation across runs). Both versions produce the same 390,677 trades.

| version | op     | p50          | p99              | p99.9            | max                     | mean            |
|---------|--------|--------------|------------------|------------------|-------------------------|-----------------|
| v1      | add    | 42 ± 0       | 301 ± 165        | 1,002 ± 627      | 128,120 ± 444,770       | 62.1 ± 14.9     |
| v2      | add    | 42 ± 0       | 201 ± 16         | 352 ± 111        | 395,405 ± 29,243        | 57.0 ± 3.3      |
| v1      | cancel | 14,893 ± 345 | 33,579 ± 12,753  | 56,544 ± 81,758  | 3,060,218 ± 11,353,277  | 15,322 ± 1,177  |
| v2      | cancel | 2 ± 10       | 84 ± 0           | 132 ± 22         | 6,333 ± 5,937           | 22.6 ± 0.9      |

**Notes:**
- Cancel mean went from ~15.3 µs to ~22.6 ns, about **680× faster**. v2's cancel p50 is below one clock tick (~42 ns), so it mostly reads as 0.
- v2's add `max` is consistently ~395 µs: almost certainly the `unordered_map` rehashing all entries when it grows. Reserving capacity up front should remove it.
- v1's ± values are inflated by one disturbed run (a ~48 ms max). The medians are stable.
