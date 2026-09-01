# Real-Time Market Data Aggregator

A low-latency, multi-threaded market data pipeline in C++20 that simulates a NASDAQ-style exchange feed, aggregates trades into live OHLCV candles, and serves them to a browser dashboard over a hand-rolled HTTP server.

## Architecture

```
FeedServer (sim NASDAQ ITCH 5.0 feed, TCP:9000)
        │
        ▼
   FeedReader
        │
        ▼
   Dispatcher ── shards by symbolID % N ──▶ per-shard SPSC queues
        │
        ▼
  AggregatorPool (N worker threads)
   └─ AggregatorWorker × N ── seqlock publish ──▶ shared CandleSlots
        │
        ▼
    Broadcast (hand-rolled HTTP server, :8080)
        │
        ▼
   dashboard.html (browser, polls /candles)
```

**Pipeline stages, each on its own thread:**
- **FeedServer** — simulates a NASDAQ exchange, broadcasting ITCH 5.0 binary messages (Add Order, Order Executed, Order Replace) over TCP for 6 symbols (AAPL, GOOGL, MSFT, AMZN, TSLA + 1 more).
- **FeedReader** — connects to FeedServer, handles TCP stream reassembly (partial/coalesced reads) and parses the length-prefixed binary protocol.
- **Dispatcher** — routes parsed `TradeEvent`s into per-shard SPSC queues via `symbolID % N`.
- **AggregatorPool / AggregatorWorker** — fixed pool of N sharded worker threads. Each worker maintains its own private in-progress candles and publishes finished updates to a shared, seqlock-protected `CandleSlot` per symbol on `'E'` (executed) events.
- **Broadcast** — a hand-rolled HTTP server (raw sockets, no framework) that seqlock-reads live candle state and serves it as JSON at `/candles`, and serves the static dashboard page itself at `/`.
- **dashboard.html** — polls `/candles` and renders a live-updating table.

## Key implementation details

- **Lock-free SPSC ring buffer** (templated, header-only, cache-line-aligned, acquire/release memory ordering) reused at every pipeline stage boundary.
- **Seqlock** used for the AggregatorWorker → Broadcast handoff, since it's a single-writer-per-symbol / multi-reader pattern and avoids blocking Broadcast's reads on worker writes.
- **No third-party HTTP or JSON libraries** — the HTTP server and JSON serialization are both hand-rolled over raw sockets, to build a real understanding of the protocol rather than depend on a framework.
- Candles accumulate for the full process lifetime (no fixed time-window resets).

## Build

```
make
```

Produces a single `pipeline` executable (`g++ -std=c++20 -O3 -march=native -flto -pthread`).

```
make clean
```

Removes the built binary.

## Run

1. Start the pipeline: `./pipeline`
2. Open a browser to `http://localhost:8080/` — the dashboard is served directly by the pipeline's own Broadcast server and polls `/candles` for live OHLCV data.

## Status

Full pipeline builds and runs end-to-end with live data across all symbols. Not yet benchmarked — FeedServer is a simulator generating events at its own pace, so a naive throughput measurement would reflect the simulator's generation rate rather than the pipeline's real capacity.
