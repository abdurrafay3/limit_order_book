#ifndef ORDER_H
#define ORDER_H
#include <cstdint>

struct TradeOrder {
  std::int64_t price; // not double because 10.1 + 0.02 == 10.03 returns false
  int order_id;
  int quantity;
  bool is_buy;
  char ticker[8];
};

struct Trade {
  std::int64_t price;
  int quantity;
  int buy_id;
  int sell_id;
};

#endif 
