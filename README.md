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
