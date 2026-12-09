
#include <atomic>
#include <chrono>
#include <cstddef>
#include <deque>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

const std::string Red = "\033[31m";
const std::string Green = "\033[32m";
const std::string Reset = "\033[0m";

enum class OrderSide : int { Buy = 1, Sell };

enum class OrderType : int { Limit = 1, Market };

class Order {
public:
  int id, price, quantity;
  OrderSide side;
  OrderType order_type;

  // default construct
  Order()
      : id(-1), price(0), quantity(0), side(OrderSide::Buy),
        order_type(OrderType::Limit) {}

  Order(int p, int q, OrderSide s, OrderType ot) {
    price = p;
    quantity = q;
    side = s;
    order_type = ot;
  }
};

struct Trade{
  int maker_id;
  int taker_id;
  int price;
  int quantity;

  Trade(int mid,int tid,int p,int qty):maker_id(mid),taker_id(tid),price(p),quantity(qty){
    
  }
  ~Trade(){

  }
};

class OrderBook {
private:
  std::atomic_int id_counter;

public:
  std::map<int, std::deque<int>, std::greater<int>> bids;
  std::map<int, std::deque<int>, std::less<int>> asks;
  std::unordered_map<int, Order> resting_orders;
  std::vector<Trade>trades;

  OrderBook() { id_counter = 0; }

  bool can_trade(Order order, Order &bestOrder) {
    if (order.order_type == OrderType::Market) {
      return true;
    }
    return order.side == OrderSide::Buy ? order.price >= bestOrder.price
                                        : order.price <= bestOrder.price;
  }

  Order *get_order(int order_id) {
    auto order_it = resting_orders.find(order_id);
    if (order_it != resting_orders.end()) {
      return &order_it->second;
    }
    return nullptr;
  }

  template <typename Level> void delete_order_id(int order_id, Level &level) {
    for (auto it = level.begin(); it != level.end(); it++) {
      if (*it == order_id) {
        level.erase(it);
        return;
      }
    }
  }
  template <typename Book> int match_order(Order &order, Book &opposite) {
    order.id=++id_counter;
    while (order.quantity > 0 && !opposite.empty()) {
      auto it = opposite.begin();
      int best = it->first;

      auto &level = it->second;
      int best_order_id = level.front();
      Order *best_order = get_order(best_order_id);
      if (best_order == nullptr) {
        std::cerr << "order not found" << std::endl;
        delete_order_id(best_order_id, level);
        return -1;
      }
      if (!can_trade(order, *best_order)) {
        break;
      }

      int fill = std::min(order.quantity, best_order->quantity);
      order.quantity -= fill;
      best_order->quantity -= fill;

      trades.push_back(Trade(best_order_id,order.id,best_order->price,fill));

      if (best_order->quantity == 0) {
        resting_orders.erase(best_order_id);
        level.pop_front();
        if (level.empty()) {
          opposite.erase(best);
        }
      }
    }
    
    if (order.quantity > 0 && order.order_type == OrderType::Limit) {
      if (order.side == OrderSide::Buy) {
        bids[order.price].push_back(order.id);
      } else {
        asks[order.price].push_back(order.id);
      }
    }
    return order.id;
  }
  int match(Order &order) {
    return order.side == OrderSide::Buy ? match_order(order, asks)
                                        : match_order(order, bids);
  }

  int place_order(Order &order) {
    int order_id = match(order);
    if ((order_id < 0)) {
      return -1;
    }
    if (order.quantity > 0 && order.order_type == OrderType::Limit) {
      resting_orders[order.id] = order;
    }
    return order.id;
  }
  bool cancel_order(int order_id) {
    Order *order = get_order(order_id);
    if (order == nullptr) {
      std::cerr << "Order not found" << std::endl;
      return false;
    }
    if (order->side == OrderSide::Buy) {
      auto level = bids.find(order->price);
      if (level == bids.end()) {
        std::cout << "level does not exist" << std::endl;
        return false;
      }
      auto &orders = level->second;
      for (auto id = orders.begin(); id != orders.end(); id++) {
        if (*id == order_id) {
          std::cout << " order found for cancellation" << std::endl;
          orders.erase(id);
          if (orders.empty()) {
            bids.erase(level);
          }
          resting_orders.erase(order_id);
          std::cout << Green + " order cancelled" + Reset << std::endl;
          return true;
        }
      }
    } else {
      auto level = asks.find(order->price);
      if (level == asks.end()) {
        std::cout << "level does not exist" << std::endl;
        return false;
      }
      auto &orders = level->second;
      for (auto id = orders.begin(); id != orders.end(); id++) {
        if (*id == order_id) {
          std::cout << " order found for cancellation" << std::endl;
          orders.erase(id);
          if (orders.empty()) {
            asks.erase(level);
          }
          resting_orders.erase(order_id);
          std::cout << Green + " order cancelled" + Reset << std::endl;
          return true;
        }
      }
    }
    return false;
  }

  void modify_order(int order_id, int price, int quantity) {
    Order *order = get_order(order_id);
    if (order == nullptr) {
      std::cout << "order not found for modification" << std::endl;
      return;
    }

    if (order->price == price) { // price is same, then level will be same
        if(quantity>order->quantity){
            auto &level = order->side==OrderSide::Buy ? bids[price]:asks[price];
            delete_order_id(order_id, level);
            level.push_back(order_id);
        }
      order->quantity = quantity;
      std::cout << "Order modified. " << std::endl;
      return;
    } else {
      order->quantity = quantity;

      if (order->side == OrderSide::Buy) {
        auto &level = bids[order->price];
        for (auto it = level.begin(); it != level.end(); it++) {
          if (*it == order_id) {
            level.erase(it);
            std::cout << "order found and remove from level for modification"
                      << std::endl;
            if (level.empty()){
                bids.erase(order->price);
            }
            break;
          }
        }
        
        order->price = price;
        Order replacement = *order;
        resting_orders.erase(order_id);
        place_order(replacement);
        std::cout << "Order modified. " << std::endl;
      }else  if (order->side == OrderSide::Sell) {
        auto &level = asks[order->price];
        for (auto it = level.begin(); it != level.end(); it++) {
          if (*it == order_id) {
            level.erase(it);
            std::cout << "order found and remove from level for modification"
                      << std::endl;
            if (level.empty()){
                asks.erase(order->price);
            }
            break;
          }
        }
        order->price = price;
        Order replacement = *order;
        resting_orders.erase(order_id);
        place_order(replacement);
        std::cout << "Order modified. " << std::endl;
      }
    }
  }

  void print() {
    std::cout << "===============Orderbook===============" << std::endl;
    for (auto it = asks.rbegin(); it != asks.rend(); it++) {
      int level_price = it->first;
      const auto &level_orders = it->second;
      for (auto order_id : level_orders) {
        Order *order = get_order(order_id);
        if (order == nullptr) {
          continue;
        }
        std::cout << Red + "asks==> " + Reset << "order_id: " << order->id
                  << "     price: " << order->price << "    qty=> "
                  << order->quantity << std::endl;
      }
    }
    for (auto it = bids.begin(); it != bids.end(); it++) {
      int level_price = it->first;
      const auto &level_orders = it->second;
      for (auto order_id : level_orders) {
        Order *order = get_order(order_id);
        if (order == nullptr) {
          continue;
        }
        std::cout << Green + "bids==> " + Reset << "order_id: " << order->id
                  << "     price: " << order->price << "    qty=> "
                  << order->quantity << std::endl;
      }
    }
  }
};

void print_error(std::string msg){
     std::cerr << Red+msg+Reset << std::endl;
}
void print_success(std::string msg){
     std::cerr << Green+msg+Reset << std::endl;
}
int main() {

  OrderBook ob;
  for (int i = 0; i < 10; i++) {
    Order o(100 + i, 10 * i, OrderSide::Buy, OrderType::Limit);
    ob.place_order(o);
  }
  ob.print();
  for (int i = 0; i < 10; i++) {
    Order o(100 * 2 * i, 10 * i, OrderSide::Sell, OrderType::Limit);
    ob.place_order(o);
  }
  ob.print();
  int choice = -1;
  while (true) {
    std::cout << "<========Orderbook menu select choice Number=========>"
              << std::endl;
    std::cout << ">1. Print Orderbook" << std::endl;
    std::cout << ">2. Place Order" << std::endl;
    std::cout << ">3. Cancel Order" << std::endl;
    std::cout << ">4. Modify Order" << std::endl;
    std::cout << ">5. Print Trades" << std::endl;
    std::cin >> choice;
    switch (choice) {
    case 1:
      ob.print();
      break;
    case 2: {
      std::cout << ">Enter Price,Quantity,Side,Ordertype" << std::endl;
      int price, qty, side, ot;
      std::cout << ">Price" << std::endl;
      std::cin >> price;
      std::cout << ">Qty" << std::endl;
      std::cin >> qty;
      std::cout << ">Side, 1 for Buy and 2 to Sell" << std::endl;
      std::cin >> side;
      std::cout << ">Order type, 1 for Limit and 2 for market" << std::endl;
      std::cin >> ot;
      if (price < 0) {
        std::cerr << "Invalid price" << std::endl;
        break;
      }
      if (qty < 0) {
        std::cerr << "Invalid quantity" << std::endl;
        break;
      }
      if (side < 1 || side > 2) {
        std::cerr << "Invalid order side" << std::endl;
        break;
      }
      if (ot < 1 || ot > 2) {
        std::cerr << "Invalid order type" << std::endl;
        break;
      }
      Order o(price, qty, static_cast<OrderSide>(side),
              static_cast<OrderType>(ot));
      int order_id = ob.place_order(o);
      std::cout << Green + "order_id: " << order_id << Reset << std::endl;
      break;
    }

    case 3: {
      int order_id;
      std::cout << "Insert order id to cancel: " << std::endl;
      std::cin >> order_id;
      ob.cancel_order(order_id);
      break;
    }

    case 4: {
      int order_id;
      std::cout << "Insert order id to modify: " << std::endl;
      std::cin >> order_id;
      std::cout << ">Enter Price and Quantity" << std::endl;
      int price, qty, side, ot;
      std::cout << ">Price" << std::endl;
      std::cin >> price;
      std::cout << ">Qty" << std::endl;
      std::cin >> qty;
      if (price < 0) {
        print_error("Invalid price");
        break;
      }
      if (qty < 0) {
        print_error("Invalid quantity");
        break;
      }

      ob.modify_order(order_id, price, qty);
      break;
    }
    case 5:{
     std::cout<<Green+"===========Trades==========="+Reset<<std::endl;
     for (auto trade: ob.trades){
      std::cout<<"Trade: maker_id: "<<trade.maker_id<<"  taker_id: "<<trade.taker_id<<"  price: "
      <<trade.price<<" quantity: "<<trade.quantity<<std::endl;
     }
     std::cout<<Green+"============================"+Reset<<std::endl;

     break;
    }
    default:{
      std::cout<<"Invalid choice, choose between above choices\n";
    }


  }
  }
  return 0;
}