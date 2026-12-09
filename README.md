# Order Book

A limit order book and matching engine in C++17, with an interactive command-line menu.

## Features

- **Limit and market orders**, buy and sell
- **Price-time priority matching**: the best price is filled first, and at the same price the oldest order is filled first
- **Partial fills**: any unfilled part of a limit order stays in the book
- **Trade reporting**: every fill records the maker (resting) order, the taker (incoming) order, the price and the quantity. Trades happen at the maker's price.
- **O(1) cancel**: each order stores its position in its price level, so a cancel does not search the level
- **Modify** a resting order's price or quantity:
  - lower quantity, same price → keeps its place in the queue
  - higher quantity, same price → moves to the back of the queue
  - new price → removed and sent back through matching
- **Result codes instead of printing**: `cancel_order` and `modify_order` return a result enum (`Ok`, `OrderNotFound`, …), and only the menu prints messages
- **Coloured book display**: asks in red, bids in green

## How it works

| Structure | Type | Purpose |
|-----------|------|---------|
| `bids` | `std::map<int, std::list<int>, std::greater<int>>` | Buy price levels, highest first |
| `asks` | `std::map<int, std::list<int>, std::less<int>>` | Sell price levels, lowest first |
| `resting_orders` | `std::unordered_map<int, Order>` | Order id → order details, including `pos`, an iterator to the order's node in its level |
| `trades` | `std::vector<Trade>` | Every fill, in order |

Each price level is a FIFO list of order ids, which gives time priority. An incoming order is matched against the opposite side until it is filled or the price no longer crosses. Any remaining limit quantity then rests in the book.

### Complexity

L = number of price levels on a side, k = number of orders at one price.

| Operation | Before | Now |
|-----------|--------|-----|
| Cancel | O(log L + k): search the level for the id | **O(1)** using the stored iterator (O(log L) only when the level becomes empty and is removed) |
| Modify, same price | O(k) | **O(1)** |
| Place / match | O(log L) per level touched | O(log L) per level touched |

## Performance

Measured on an Apple M2 Pro, `clang++ -O2`, 200,000 operations per scenario, median of three runs. Throughput is millions of operations per second; latency is per operation.

| Scenario | Before (deque + search) | Now (list + stored iterator) |
|----------|-------------------------|------------------------------|
| Cancel, 20,000 orders per level | 0.22 M ops/s, p50 3.5 µs | **3.8 M ops/s, p50 166 ns** |
| Cancel, 200 orders per level | 2.8 M ops/s, p50 ~300 ns | **4.3 M ops/s, p50 167 ns** |
| Market order sweeping 5 levels | 0.4 M ops/s, p50 1.7 µs | **1.2 M ops/s, p50 666 ns** |
| Mixed: 60% limit, 30% cancel, 10% market | 5.4 M ops/s, p50 ~150 ns | **6.7 M ops/s, p50 125 ns** |
| Market order filling 1 resting order | 12–15 M ops/s, p50 42 ns | 8.5 M ops/s, p50 83 ns |

Cancel on deep price levels is about **17× faster in throughput and 21× lower in median latency**, and its cost no longer depends on how many orders share a price.

**Trade-off:** `std::list` allocates memory for every order and scatters nodes across memory, so a single fill got slower (42 → 83 ns). The next step, an intrusive list with orders in a pre-allocated pool, is meant to remove that cost.

## Build and run

Requires a C++17 compiler (the script uses `clang++`).

```bash
./run.sh
```

or

```bash
clang++ -std=c++17 -O2 orderbook.cpp -o orderbook && ./orderbook
```

To check for memory errors while developing:

```bash
clang++ -std=c++17 -g -fsanitize=address,undefined orderbook.cpp -o orderbook && ./orderbook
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

When placing an order, enter the price, quantity, side (`1` = Buy, `2` = Sell) and order type (`1` = Limit, `2` = Market). The program prints the new order's id (ids start at 1), which you can use to cancel or modify the order.

## Known limitations

- Modifying an order's price gives it a new id, and the new id is not returned to the caller.
- Modifying an order to quantity 0 does not cancel it.
- Any quantity of a market order left over after the opposite side runs out is dropped without a report.

## Roadmap

- Randomized testing against a simple reference order book
- Intrusive order list with a pre-allocated pool (no allocation while matching)
- Array of price levels indexed by price instead of `std::map`
- Replay of NASDAQ ITCH 5.0 market data
