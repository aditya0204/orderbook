# Order Book

A simple limit order book and matching engine in C++17, with an interactive command-line menu.

## Features

- **Limit and market orders**, buy and sell
- **Price-time priority matching**: the best price is filled first, and at the same price the oldest order is filled first
- **Partial fills**: any unfilled part of a limit order stays in the book
- **Cancel** a resting order by its id
- **Modify** a resting order's price or quantity (a new price sends it back through matching)
- **Coloured book display**: asks in red, bids in green

## How it works

| Structure | Type | Purpose |
|-----------|------|---------|
| `bids` | `std::map<int, std::deque<int>, std::greater<int>>` | Buy price levels, highest first |
| `asks` | `std::map<int, std::deque<int>, std::less<int>>` | Sell price levels, lowest first |
| `resting_orders` | `std::unordered_map<int, Order>` | Order id → order details |

Each price level is a FIFO queue of order ids, which gives time priority. An incoming order is matched against the opposite side until it is filled or the price no longer crosses. Any remaining limit quantity then rests in the book.

## Build and run

Requires a C++17 compiler (the script uses `clang++`).

```bash
./run.sh
```

or

```bash
clang++ --std=c++17 orderbook.cpp -o orderbook && ./orderbook
```

## Usage

On start, the program fills the book with sample buy and sell orders, prints it, and then shows a menu:

```
>1. Print Orderbook
>2. Place Order
>3. Cancel Order
>4. Modify Order
>5. Print Trades
```

When placing an order, enter the price, quantity, side (`1` = Buy, `2` = Sell) and order type (`1` = Limit, `2` = Market). The program prints the new order's id, which you can use to cancel or modify the order.
