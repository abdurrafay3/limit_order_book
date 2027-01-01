#include "limitorder.h"
#include "limitorderv2.h"
#include <cassert>
#include <cstdio>

template <typename Book>
void run_tests() {
  Book b;
  b.add({10050, 1, 100, false, "X"}); // sell 100 @ 10050
  assert(b.asks[10050].front().quantity == 100);

  std::vector<Trade> t = b.add({10060, 2, 60, true, "X"}); // buy 60 @ 10060 crosses
  // trades at the resting sell's price (10050), not the buyer's limit (10060)
  assert(t.size() == 1);
  assert(t[0].price == 10050 && t[0].quantity == 60 && t[0].buy_id == 2 && t[0].sell_id == 1);
  assert(b.asks.at(10050).front().quantity == 40);
  assert(b.bids.empty());
  // first we add orders then cancel it 
  std::vector<Trade> a1 = b.add({9600, 3, 90, false});
  std::vector<Trade> a2 = b.add({9200, 4, 50, true});
  std::vector<Trade> a3 = b.add({9200, 5, 30, true});
  // none of these cross (best ask is 9600 or 10050, bids are at 9200), so no trades
  assert(a1.empty() && a2.empty() && a3.empty());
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
  assert(a4.empty());
  std::vector<Trade> a5 = b.add({9200, 7, 40, false});
  // sell 40 fills order 5 (30) first, then 10 of order 6, at the resting price
  assert(a5.size() == 2);
  assert(a5[0].price == 9200 && a5[0].quantity == 30 && a5[0].buy_id == 5 && a5[0].sell_id == 7);
  assert(a5[1].price == 9200 && a5[1].quantity == 10 && a5[1].buy_id == 6 && a5[1].sell_id == 7);
  // checking oldest order fills first
  assert(b.bids.at(9200).front().order_id == 6);
  assert(b.bids.at(9200).front().quantity == 50);
  puts("all tests passed");
}
int main() {
  run_tests<LimitOrderBookV1>();
  run_tests<LimitOrderBookV2>();
}
