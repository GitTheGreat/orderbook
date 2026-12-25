# Limit Order Book (C++)

A single-instrument limit order book with a price-time priority matching engine, written in C++17.
It reads order commands from standard input and prints every event (accepted, trade, filled, resting, cancelled, rejected).

## What it does

- **Limit orders:** a buy matches against the cheapest asks, a sell against the highest bids, as long as the prices cross.
- **Price-time priority:** better price first; at the same price, the order that arrived first fills first.
- **Trade price:** a trade happens at the resting order's price (the order already in the book).
- **Partial fills:** an order that is only partly filled keeps the rest of its quantity resting in the book.
- **Cancel:** removes a resting order, including one that was partly filled.
- **Validation:** rejects a quantity or price of 0 or below, a reused order id, and a cancel of an id that is not resting.

## Commands

| Command | Meaning |
|---|---|
| `BUY <id> <price> <qty>` | add a buy limit order |
| `SELL <id> <price> <qty>` | add a sell limit order |
| `CANCEL <id>` | cancel a resting order |
| `PRINT` | print the book (asks lowest first, bids highest first) |

Prices are whole numbers of ticks (for example, cents), so there are no floating-point rounding errors.

## Example

```
$ ./orderbook < tests/matching.in
...
ACCEPTED id=5 side=BUY price=101 qty=10
TRADE buy=5 sell=2 price=100 qty=3
FILLED id=2
TRADE buy=5 sell=3 price=100 qty=4
FILLED id=3
TRADE buy=5 sell=1 price=101 qty=3
FILLED id=5
```

## Design

| Part | Data structure | Why |
|---|---|---|
| Bids | `map<long long, list<Order>, greater<long long>>` | price levels kept sorted, best (highest) bid first |
| Asks | `map<long long, list<Order>>` | best (lowest) ask first |
| One price level | `list<Order>` | keeps arrival order, and removing from the middle is O(1) |
| Cancel lookup | `map<int, Locator>` (id → side, price, list iterator) | cancel goes straight to the order without scanning the level |
| Used ids | `set<int>` | an id is never reused, even after the order is filled or cancelled |

Empty price levels are erased, so the best price is always `begin()` of each map.

| Operation | Time |
|---|---|
| add (no match) | O(log P) |
| each fill while matching | O(1) after finding the best level in O(log P) |
| cancel | O(log N + log P) |

(P = number of price levels, N = number of resting orders.)

## Build and test

```
g++ -std=c++17 -O2 -o orderbook main.cpp
./orderbook < tests/cancel.in
./run_tests.sh
```

`run_tests.sh` runs each `tests/*.in` and compares the output with `tests/*.expected`.
The code was also checked with AddressSanitizer and UndefinedBehaviorSanitizer.

## What I learned

- A bug that passed my first tests: a filled order was not removed from the cancel index, so a later cancel used a handle to deleted memory. The sanitizer caught it as a heap-use-after-free. The fix was giving each container one job: `usedIds` only grows, while `index` holds only orders that are resting right now.

## Planned (v2)

- Market and immediate-or-cancel (IOC) orders
- Modify (change quantity or price)
- A benchmark (orders per second), comparing `map` and `unordered_map` for the id index
- Skipping the rest of the line after an unknown command (now each extra word is reported separately)
