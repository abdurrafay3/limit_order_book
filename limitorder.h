#ifndef LIMIT_ORDER_H
#define LIMIT_ORDER_H

#include "order.h"
#include <algorithm>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <vector>

struct Trade {
  std::int64_t price;
  int quantity;
  int buy_id;
  int sell_id;
};

/**A helper that searches for an order_id in T*/
template <typename Map>
bool searchHelper(Map& mapToSearch, int order_id) {
  auto it = mapToSearch.begin();
  while (it != mapToSearch.end()) {
    auto& queue = it->second;
    for (auto queue_it = queue.begin(); queue_it != queue.end(); queue_it++) {
      if (queue_it->order_id == order_id) {
        queue_it = queue.erase(queue_it);
        if (queue.empty()) it = mapToSearch.erase(it);
        return true;
      }
    }
    it++;
  }
  return false;
}

struct LimitOrderBook {
  std::map<std::int64_t, std::deque<TradeOrder>, std::greater<std::int64_t>>
      bids;
  std::map<std::int64_t, std::deque<TradeOrder>> asks;

  std::vector<Trade> add(TradeOrder o) {
    std::vector<Trade> trades; // tracks the trades that happen
    int remaining_qty = o.quantity;
    if (o.is_buy) {
      for (auto it = asks.begin();
           it != asks.end() && remaining_qty > 0 && it->first <= o.price;) {
        auto &queue = it->second;
        while (remaining_qty > 0 && !queue.empty()) {
          auto &order = queue.front();
          int fill = std::min(remaining_qty, order.quantity);
          remaining_qty -= fill;
          order.quantity -= fill;
          Trade ourTrade{order.price, fill, o.order_id, order.order_id};
          trades.push_back(ourTrade);
          if (order.quantity == 0)
            queue.pop_front();
        }
        if (queue.empty())
          it = asks.erase(it);
      }
      if (remaining_qty > 0) {
        o.quantity = remaining_qty;
        bids[o.price].push_back(o);
      }
    } else {
      // iterate through the bids
      auto outer_it = bids.begin();
      while (outer_it != bids.end() && remaining_qty > 0 &&
             outer_it->first >= o.price) {
        // get the queue
        auto &queue = outer_it->second;
        while (remaining_qty > 0 && !queue.empty()) {
          auto &order = queue.front();
          // if the buying price is greater than equal to the
          // selling price
          int fit = std::min(remaining_qty, order.quantity);
          remaining_qty -= fit;
          order.quantity -= fit;
          Trade ourTrade{order.price, fit, order.order_id, o.order_id};
          trades.push_back(ourTrade);
          if (order.quantity == 0)
            queue.pop_front();
        }
        if (queue.empty())
          outer_it = bids.erase(outer_it);
      }
      if (remaining_qty > 0) {
        o.quantity = remaining_qty;
        asks[o.price].push_back(o);
      }
    }
    return trades;
  }

  /** Return true if it was found. Otherwise, returns false*/
  bool cancel(int order_id) {
    // first we iterate through bids
    auto bid_it = bids.begin();
    while (bid_it != bids.end()) {
      auto &queue = bid_it->second;
      for (auto queue_it = queue.begin(); queue_it != queue.end(); queue_it++) {
        if (queue_it->order_id == order_id) {
          // we found so we remove it from this queue
          queue_it = queue.erase(queue_it);
          if (queue.empty())
            bid_it = bids.erase(bid_it);
          return true;
        }
      }
      bid_it++;
    }
    // now we iterate through asks

    while (bid_it != asks.end()) {
      auto &queue = bid_it->second;
      for (auto queue_it = queue.begin(); queue_it != queue.end(); queue_it++) {
        if (queue_it->order_id == order_id) {
          // we found so we remove it from this queue
          queue_it = queue.erase(queue_it);
          if (queue.empty())
            bid_it = asks.erase(bid_it);
          return true;
        }
      }
      bid_it++;
    }
    return false;
  }
};

#endif
