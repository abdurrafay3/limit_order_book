#ifndef LIMIT_ORDER_V2_H
#define LIMIT_ORDER_V2_H
#include "order.h"
#include <vector>
#include <functional>
#include <cstdint>
#include <algorithm>
#include <iterator>
#include <list>
#include <map>
#include <unordered_map>

struct HashMapEntry {
  bool is_buy;
  std::int64_t price;
  std::list<TradeOrder>::iterator iterator;
};

struct LimitOrderBookV2 {
  std::map<std::int64_t, std::list<TradeOrder>, std::greater<std::int64_t>> bids;
  std::map<std::int64_t, std::list<TradeOrder>> asks;
  std::unordered_map<int, HashMapEntry> iterator_map; // maps order_ids to the iterator
  std::vector<Trade> add(TradeOrder o);

  bool cancel(int order_id);
};

std::vector<Trade> LimitOrderBookV2::add(TradeOrder o) {
    bool is_buy = o.is_buy;
    int remaining_qty = o.quantity;
    std::vector<Trade> trades;
    if (is_buy) {
      // first check whether that level exist
      for (auto it = asks.begin(); it != asks.end() && it->first <= o.price && remaining_qty > 0; ) {
        // try to get ask much from all the orders in this level
        auto& queue = it->second;
        while (!queue.empty() && remaining_qty > 0) {
          auto& order = queue.front();
          int fill = std::min(remaining_qty, order.quantity);
          order.quantity -= fill;
          remaining_qty -= fill;
          Trade ourTrade = {order.price, fill, o.order_id, order.order_id};
          trades.push_back(ourTrade);
          if (order.quantity == 0) {
            iterator_map.erase(order.order_id);
            queue.pop_front();
          }
        }
        if (queue.empty()) it = asks.erase(it);
        else it++;
      }
      if (remaining_qty > 0) {
        o.quantity = remaining_qty;
        auto& level = bids[o.price];
        level.push_back(o);
        // we also add it to the iterator_map here
        iterator_map[o.order_id] = {o.is_buy, o.price, std::prev(level.end())};
      }
    }
    else {
      for (auto it = bids.begin(); it != bids.end() && it->first >= o.price && remaining_qty > 0;) {
        auto& queue = it->second;
        while (!queue.empty() && remaining_qty > 0) {
          auto& order = queue.front();
          int fill = std::min(order.quantity, remaining_qty);
          order.quantity -= fill;
          remaining_qty -= fill;
          Trade ourTrade = {order.price, fill, order.order_id, o.order_id};
          trades.push_back(ourTrade);
          if (order.quantity == 0) {
            iterator_map.erase(order.order_id);
            queue.pop_front();
          }
        }
        if (queue.empty()) it = bids.erase(it);
        else it++;
      }
      if (remaining_qty > 0) {
        o.quantity = remaining_qty;
        auto& level = asks[o.price];
        level.push_back(o);
        iterator_map[o.order_id] = {o.is_buy, o.price, std::prev(level.end())};
      }
    }
    return trades;
  }

  bool LimitOrderBookV2::cancel(int order_id) {
    auto find = iterator_map.find(order_id);
    if (find == iterator_map.end()) return false; // the order_id does not exist
    HashMapEntry& entry = find->second;
    auto& level = entry.is_buy ? bids[entry.price] : asks[entry.price];
    level.erase(entry.iterator);
    if (level.empty()) {
      if (entry.is_buy) bids.erase(entry.price);
      else asks.erase(entry.price);
    }
    iterator_map.erase(order_id);
    return true;
  }

#endif
