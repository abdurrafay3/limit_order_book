#include "limitorder.h"
#include <cassert>
#include <cstdio>

int main() {
  LimitOrderBook b;
  b.add({10050, 1, 100, false, "X"}); // sell 100 @ 10050
  assert(b.asks[10050].front().quantity == 100);

  b.add({10060, 2, 60, true, "X"}); // buy 60 @ 10060 crosses
  assert(b.asks.at(10050).front().quantity == 40);
  assert(b.bids.empty());
  puts("all tests passed");
}
