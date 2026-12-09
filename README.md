# orderbook

A limit order book and matching engine I wrote in C++17 to learn how exchanges match orders. It runs as a small command line program where you can place, cancel and modify orders and see the book and trades.

## What it does

- Limit and market orders on both sides
- Price-time priority: best price first, and at the same price, whoever came first
- Partial fills, the rest of a limit order stays in the book
- Records every trade with maker id, taker id, price and quantity (trade price is the resting order's price)
- Cancel and modify by order id

For modify, if you lower the quantity the order keeps its place in the queue. If you raise it, it goes to the back. If you change the price it gets taken out and placed again like a new order.

## How it's built

Bids and asks are `std::map`s from price to a `std::list` of order ids, so each price level is a FIFO queue. All resting orders are kept in an `unordered_map` by id.

The first version used a `std::deque` for each level, which meant cancelling an order had to search through the whole level to find it. Now every order keeps an iterator to its spot in the list, so cancel just erases it directly, O(1) instead of O(k).

## Performance

I benchmarked it on my M2 Pro (clang, -O2, 200k operations per test):

| Test | deque version | list version |
|------|---------------|--------------|
| cancel, 20k orders per level | 0.22M ops/s, 3.5 µs median | 3.8M ops/s, 166 ns median |
| cancel, 200 orders per level | 2.8M ops/s, ~300 ns | 4.3M ops/s, 167 ns |
| market order through 5 levels | 0.4M ops/s, 1.7 µs | 1.2M ops/s, 666 ns |
| mixed limit/cancel/market | 5.4M ops/s, ~150 ns | 6.7M ops/s, 125 ns |
| market order, single fill | 12-15M ops/s, 42 ns | 8.5M ops/s, 83 ns |

Cancel on a busy price level went from 3.5 µs to about 166 ns. Single fills got a bit slower though, because `std::list` allocates a node for every order.

## Running it

```bash
./run.sh
```

or

```bash
clang++ -std=c++17 -O2 orderbook.cpp -o orderbook && ./orderbook
```

It starts with some sample orders in the book and then shows a menu:

```
>1. Print Orderbook
>2. Place Order
>3. Cancel Order
>4. Modify Order
>5. Print Trades
```

To place an order you enter price, quantity, side (1 buy, 2 sell) and type (1 limit, 2 market). It prints the order id, which you use for cancel or modify.
