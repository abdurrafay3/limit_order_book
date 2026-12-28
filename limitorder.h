#ifndef LIMIT_ORDER_H
#define LIMIT_ORDER_H

#include <cstdint>
#include <functional>
#include <map>
#include <deque>
#include "order.h"

struct LimitOrderBook {
  std::map<std::uint64_t, std::deque<TradeOrder>, std::greater<std::uint64_t>> bids;  
  std::map<std::uint64_t, std::deque<TradeOrder>> asks;
};


#endif
