# Market Simulator

A C++20 market simulator for experimenting with limit-order-book mechanics, client/server order flow, and real-time market-data distribution.

Market Simulator is built around a small but practical exchange-style architecture: a matching engine owns the book, a TCP order service accepts client commands, a UDP multicast service publishes book snapshots, and a sample client demonstrates how trading applications can connect to both sides of the system.

## Why This Project Is Interesting

Most trading examples stop at an in-memory order book. This project goes further: it wraps the book in a runnable market server, gives clients a binary order-entry path, publishes market data separately, and keeps the matching logic isolated enough to test and reuse.

That makes it useful as:

- a learning project for market microstructure and price-time priority
- a systems-programming playground for sockets, epoll, multicast, and threading
- a clean base for adding strategies, persistence, binary logging, richer instruments, or benchmark tooling
- a compact C++ codebase where the domain model is easy to follow without losing the shape of a real exchange system

## Core Features

### Limit Order Book Matching

The matching engine supports the core order lifecycle:

- Add buy and sell orders
- Generate server-side order IDs
- Match crossing orders immediately
- Support partial fills
- Cancel resting orders by ID
- Modify existing orders
- Retrieve trade history for an order
- Expose the current bid and ask books

The book uses price-prioritized maps and FIFO queues at each price level:

- Bids are sorted from highest price to lowest price.
- Asks are sorted from lowest price to highest price.
- Orders at the same price rest in insertion order.
- Trades execute at the resting order price.
- Quantity reductions keep queue position.
- Price changes or quantity increases are treated like cancel-and-replace, which gives the modified order a new ID.

### Order Entry Service

The server exposes an order-entry service on TCP port `8080`.

It uses:

- POSIX sockets
- `epoll` for connection/event handling
- `TCP_NODELAY` for lower-latency request/response behavior
- a compact length-prefixed binary message format
- explicit client registration by client ID

Supported order operations:

| Opcode | Request | Response |
| --- | --- | --- |
| `0` | New `Order` | Generated `uint64_t` order ID |
| `1` | Cancel `uint64_t` order ID | `bool` success flag |
| `2` | Modify `Order` | New `uint64_t` order ID, or `0` on failure |

### Market Data Feed

The data service publishes order-book snapshots over UDP multicast:

- Multicast group: `239.0.0.1`
- Port: `12345`
- Snapshot cadence: once per second
- Payload: bid count, bid orders, ask count, ask orders

This separation mirrors real trading systems: order entry is a reliable command path, while market data is a fast broadcast stream that many listeners can consume.

### Client Library and Demo Client

The client side is split into two agents:

- `OrderAgent` connects to the TCP order service, registers the client, and sends add/cancel/modify requests.
- `BookListenerAgent` joins the multicast group and receives book updates on a background thread.

The included `client` executable demonstrates a realistic lifecycle:

1. Subscribe to the book feed.
2. Connect to the order service.
3. Send a buy order.
4. Cancel it.
5. Attempt a modification.
6. Submit sell and buy orders that can interact in the book.
7. Disconnect cleanly.

### Logging

The logging utility provides timestamped messages with:

- severity level
- source file
- source line
- optional `errno` text for system-call failures
- stdout logging by default or file logging when configured

The server entry point configures file logging to `../logs/server_logs.log`.

### Matching Engine Tests

The repository includes GoogleTest coverage for the matching engine in `src/market/matching_engine/matching_engine_test.cpp`.

Covered scenarios include:

- add-order matching
- cancel success and failure
- modify behavior
- trade lookup by order ID

The test source is present and ready to wire into a local CMake test target if you want automated `ctest` integration.

## Architecture

```mermaid
flowchart LR
    Client["Market Client"]
    OrderAgent["OrderAgent<br/>TCP commands"]
    BookAgent["BookListenerAgent<br/>UDP multicast listener"]
    Server["Market Server"]
    OrderService["OrderService<br/>TCP :8080"]
    DataService["DataService<br/>UDP multicast :12345"]
    Engine["MatchingEngine<br/>limit order book"]

    Client --> OrderAgent
    Client --> BookAgent
    OrderAgent -->|new / cancel / modify| OrderService
    OrderService --> Engine
    Engine --> DataService
    DataService -->|book snapshots| BookAgent
    Server --> OrderService
    Server --> DataService
    Server --> Engine
```

## Repository Layout

```text
.
|-- CMakeLists.txt
|-- src
|   |-- entry_points
|   |   |-- client.cpp
|   |   `-- server.cpp
|   |-- market
|   |   |-- client
|   |   |   |-- market_client.*
|   |   |   |-- order_agent.cpp
|   |   |   `-- book_listener_agent.cpp
|   |   |-- common
|   |   |   |-- common.*
|   |   |   `-- structures.h
|   |   |-- matching_engine
|   |   |   |-- matching_engine.*
|   |   |   `-- matching_engine_test.cpp
|   |   |-- server
|   |   |   `-- market_server.*
|   |   `-- service
|   |       |-- order_service.*
|   |       `-- data_service.*
|   `-- tools
|       `-- log
`-- tools
    `-- workflow.py
```

## Requirements

- CMake `3.10+`
- A C++20 compiler
- Linux or another POSIX-like environment with:
  - pthreads
  - TCP/UDP sockets
  - multicast support
  - `epoll`

On Windows, use WSL or a Linux VM because the networking layer depends on Linux/POSIX headers such as `sys/epoll.h`, `arpa/inet.h`, and `unistd.h`.

## Build

From the repository root:

```bash
cmake -S . -B build
cmake --build build
```

The runnable binaries are emitted to:

```text
build/bin/server
build/bin/client
```

## Run the Demo

Start the market server in one terminal:

```bash
mkdir -p build/logs
cd build/bin
./server
```

Start the demo client in another terminal:

```bash
cd build/bin
./client
```

The server starts the market-data publisher and the TCP order service. The client subscribes to multicast data, connects to the order service, sends sample orders, and prints order responses.

Stop the server with `Ctrl+C`.

## Using the Matching Engine Directly

You can use the matching engine as an in-process library without running the socket services:

```cpp
#include "market/matching_engine/matching_engine.h"

MatchingEngine engine;

auto buy_id = engine.AddOrder(Order{
    .price = 100.50,
    .id = 0,
    .quantity = 10,
    .side = kSideBuy,
});

auto sell_id = engine.AddOrder(Order{
    .price = 100.25,
    .id = 0,
    .quantity = 4,
    .side = kSideSell,
});

auto trades = engine.GetTradesFor(buy_id);
```

`AddOrder` assigns the authoritative order ID, so callers should use the returned value rather than the `id` field passed in the request.

## Binary Protocol Notes

TCP messages use a one-byte length prefix followed by the payload. After connecting, a client first sends its `uint32_t` client ID. Order commands then use this shape:

```text
[uint8_t message_length][uint8_t opcode][payload]
```

Market-data snapshots are sent over UDP multicast as:

```text
[uint32_t bid_count][Order bid_0]...[Order bid_n]
[uint32_t ask_count][Order ask_0]...[Order ask_n]
```

The current `Order` structure is:

```cpp
struct Order {
    double price;
    uint64_t id;
    uint32_t quantity;
    bool side;
};
```

The current `Trade` structure is:

```cpp
struct Trade {
    uint64_t buy_order_id;
    uint64_t sell_order_id;
    double price;
    uint32_t quantity;
};
```

## Development Helper

`tools/workflow.py` scans TODO comments, stores them in SQLite, lists open items, and marks items fixed.

Example:

```bash
python tools/workflow.py gather src
python tools/workflow.py list
python tools/workflow.py fix 14
```

## What Makes It Good

Market Simulator is good because it balances clarity with real systems shape. The matching engine is small enough to reason about, but it still models important exchange behavior: price priority, FIFO queues, partial fills, cancel/replace semantics, and trade attribution.

The networking design is also practical. Order entry and market data are separated, which keeps command handling and broadcast data flow independent. The server uses event-driven TCP handling for clients, while the book feed uses multicast so more listeners can subscribe without changing the order path.

Finally, the project is easy to extend. The modules are cleanly separated by responsibility, the CMake layout is straightforward, the protocol is compact, and the existing tests document the expected behavior of the most important component: the matching engine.

## Good Next Extensions

- Add a CMake test target for `matching_engine_test.cpp`.
- Add protocol constants for operation codes and default ports.
- Add a request-specific order DTO so clients do not send unused order IDs for new orders.
- Add trade callbacks or a trade feed.
- Add binary logging and replay.
- Add benchmark scenarios for matching latency and throughput.
- Add support for multiple instruments.
