### Overview
- In-memory per-symbol `OrderBook` with price buckets, FIFO queues per price (price-time priority).
- `MatchingEngine` performs matching on submit: marketable orders cross best level(s) first (internal protection), remainder handling by type.

### Data structures
- `OrderBook.bids`: dict price -> PriceLevel (highest-first operations)
- `OrderBook.asks`: dict price -> PriceLevel (lowest-first operations)
- `PriceLevel.order_ids`: deque preserving arrival order
- `orders`: map id -> Order (remaining qty tracked)

### Algorithm
- On submit, optional FOK pre-check scans depth to ensure full fill at acceptable prices.
- Matching loop consumes from best level, iterating maker FIFO; produces `Trade` events.
- After fill, updates level totals; removes fully filled orders.
- Emits BBO updates if changed.

### Performance
- Python prototype targets >1k orders/sec on typical dev hardware; critical paths avoid unnecessary allocations. Further speedups: Cython, PyPy, Rust/C++ core.
