#include "limitorder.h"
#include <cassert>
#include <cstdio>

int main() {
  LimitOrderBookV1 b;
  b.add({10050, 1, 100, false, "X"}); // sell 100 @ 10050
  assert(b.asks[10050].front().quantity == 100);

  b.add({10060, 2, 60, true, "X"}); // buy 60 @ 10060 crosses
  assert(b.asks.at(10050).front().quantity == 40);
  assert(b.bids.empty());
  // first we add orders then cancel it 
  std::vector<Trade> a1 = b.add({9600, 3, 90, false});
  std::vector<Trade> a2 = b.add({9200, 4, 50, true});
  std::vector<Trade> a3 = b.add({9200, 5, 30, true});
  bool result3 = b.cancel(3);
  bool result4 = b.cancel(4);
  bool cancel_non_existing_id = b.cancel(6);
  // cancel an id that does not exist 
  assert(cancel_non_existing_id == false);
  // cancel an id that has already been cancelled before
  bool cancelled_already = b.cancel(3);
  assert(cancelled_already == false);
  // check cancel worked on id 3
  assert(b.asks.count(9600) == 0);
  assert(b.bids.at(9200).size() == 1);
  assert(b.bids.at(9200).front().order_id == 5);
  std::vector<Trade> a4 = b.add({9200, 6, 60, true});
  b.add({9200, 7, 40, false});
  // checking oldest order fills first 
  assert(b.bids.at(9200).front().order_id == 6);
  assert(b.bids.at(9200).front().quantity == 50);
  puts("all tests passed");
}
