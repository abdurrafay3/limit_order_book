#include <iostream>
#include "limitorder.h"
#include <numeric>
#include "limitorderv2.h"
#include "order.h"
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cstdint>

struct Op {
  bool is_cancel;
  TradeOrder order;
  int cancel_id;
};

struct Latencies {
  std::vector<std::int64_t> add_latencies;
  std::vector<std::int64_t> cancel_latencies;
  std::int64_t trade_count;
  std::vector<Trade> all_trades;
};

bool same(const Trade& t1, const Trade& t2) {
  return t1.price == t2.price && t1.quantity == t2.quantity && t1.buy_id == t2.buy_id && t1.sell_id == t2.sell_id;
}

/** The generator that runs all the operations */
template <typename Book>
Latencies runOperations(const std::vector<Op>& operations) {
  Book b;
  Latencies latencies;
  latencies.cancel_latencies.reserve(operations.size());
  latencies.add_latencies.reserve(operations.size());
  latencies.all_trades.reserve(operations.size());
  std::int64_t trade_count = 0;
  for (const Op& op : operations) {
    auto start = std::chrono::steady_clock::now();
    auto end = start;
    if (op.is_cancel) {
      b.cancel(op.cancel_id);
      end = std::chrono::steady_clock::now();
      std::int64_t duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
      latencies.cancel_latencies.push_back(duration);
    }
    else {
      std::vector<Trade> ourTrades = b.add(op.order);
      end = std::chrono::steady_clock::now();
      latencies.all_trades.insert(latencies.all_trades.end(), ourTrades.begin(), ourTrades.end());
      std::int64_t duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
      trade_count += ourTrades.size();
      latencies.add_latencies.push_back(duration);
    }
  }
  latencies.trade_count = trade_count;
  return latencies;
}

void generate_report(const char* name, std::vector<std::int64_t> latencies) {
  std::sort(latencies.begin(), latencies.end());
  size_t n = latencies.size();
  int p99 = latencies[n * 99 / 100]; 
  int median = latencies[n / 2];
  int p999 = latencies[n * 999/1000];
  std::int64_t max_val = latencies.back();
  double mean_val = std::accumulate(latencies.begin(), latencies.end(), std::int64_t{0}) / static_cast<double>(n);
  printf("%-6s n=%zu p50=%lld p99=%lld p99.9=%lld max=%lld mean=%.1f ns Trade count:  \n", name, n, (long long)median, (long long)p99, (long long)p999, (long long)max_val, mean_val);
}

int main() {
  long long N = 1'000'000;
  std::vector<Op> operations;
  operations.reserve(N);
  std::vector<int> live_ids; // ids that have already been added
  std::mt19937 rng(42);
  std::uniform_int_distribution<int> coin(0, 1); // 50/50 buy or sell 
  std::uniform_int_distribution<int> offset(-50, 50); // offset from mid price
  std::uniform_int_distribution<int> qty(1, 100); // quantity between 1 and
                                                  // 100
  int next_id = 1;
  int cancel_id = next_id;
  std::int64_t mid = 10000;
  for (int i = 0; i < N; i++) {
    int quantity = qty(rng);
    int priceOffset = offset(rng);
    bool is_cancel = coin(rng) && !live_ids.empty();
    bool is_buy = coin(rng);
    std::int64_t price = mid + priceOffset;
    TradeOrder order{price, next_id, quantity, is_buy, "X"};
    if (i % 1000 == 0) mid += coin(rng) ? 1 : -1;
    if (is_cancel) {
      cancel_id = live_ids[std::uniform_int_distribution<size_t>(0, live_ids.size() - 1)(rng)];
      Op ourOperation = {is_cancel, {}, cancel_id};
      operations.push_back(ourOperation);
    }
    else {
      Op ourOperation = {is_cancel, order, cancel_id};
      live_ids.push_back(next_id);
      next_id++;
      operations.push_back(ourOperation);
    }
  }
  // now we run the generator
  Latencies latenciesv1 = runOperations<LimitOrderBookV1>(operations);
  Latencies latenciesv2 = runOperations<LimitOrderBookV2>(operations);
  size_t v2_size = latenciesv2.all_trades.size();
  size_t v1_size = latenciesv1.all_trades.size();
  if (v1_size != v2_size) {
    printf("Latencies v1 size: %zu Latencies v2 trades size: %zu \n", v1_size, v2_size);
    return 1;
  }
  size_t i = 0;
  for (; i < v1_size; i++) {
    if (!same(latenciesv1.all_trades[i], latenciesv2.all_trades[i])) {
      printf("Orders are not the same at index: %d \n", i);
      break;
    }
  }
  if (i == v1_size) std::cout << "All trades match\n";
  std::cout << "Latencies for version 1\n";
  std::cout << "Generating report for add latencies\n";
  generate_report("add", latenciesv1.add_latencies);
  std::cout << "Generating report for cancel latencies\n";
  generate_report("cancel", latenciesv1.cancel_latencies);
  printf("Trade count: %lld", latenciesv1.trade_count);
  std::cout << "Latencies for version 2\n";
  std::cout << "Generating report for add latencies\n";
  generate_report("add", latenciesv2.add_latencies);
  std::cout << "Generating report for cancel latencies\n";
  generate_report("cancel", latenciesv2.cancel_latencies);
  printf("Trade count: %lld", latenciesv2.trade_count);
}
