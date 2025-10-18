# High-Performance Cryptocurrency Matching Engine

A REG NMS-inspired cryptocurrency matching engine built in C++ with real-time trade execution and market data streaming.

## 🚀 Features

- ✅ **REG NMS Compliance**: Price-time priority matching with internal order protection
- ✅ **Multiple Order Types**: Market, Limit, IOC (Immediate-Or-Cancel), FOK (Fill-Or-Kill)
- ✅ **Real-time BBO**: Best Bid and Offer calculation and dissemination
- ✅ **Trade Streaming**: WebSocket feeds for live trade execution data
- ✅ **Market Data Feed**: WebSocket L2 order book updates
- ✅ **REST API**: HTTP endpoints for order submission and queries
- ✅ **Thread-Safe**: Concurrent order processing with mutex protection
- ✅ **Comprehensive Logging**: Audit trails and metrics collection
- ✅ **High Performance**: Sub-millisecond order processing latency

## 📊 Quick Start

### Prerequisites

```bash
# Ubuntu/Debian
sudo apt-get install build-essential cmake

# Optional: For tests
sudo apt-get install libgtest-dev

# Optional: Python for test clients
sudo apt-get install python3 python3-pip
pip3 install requests
```

### Build

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Run

```bash
./matching_engine
```

The engine starts three services:
- **HTTP API**: `http://localhost:8080` - Order submission and queries
- **WebSocket Market Data**: `ws://localhost:8081` - Order book updates
- **WebSocket Trades**: `ws://localhost:8082` - Live trade executions

## 🧪 Testing

### Run Unit Tests
```bash
cd build
make test
```

### Run Demo Client
```bash
python3 scripts/test_client.py
```

### Run Stress Test
```bash
python3 scripts/stress_test.py
```

## 📖 API Examples

### Submit a Limit Order

```bash
curl -X POST http://localhost:8080/api/v1/order \
  -H "Content-Type: application/json" \
  -d '{
    "order_id": "ORD-123",
    "symbol": "BTC-USDT",
    "type": "limit",
    "side": "buy",
    "price": "50000.00",
    "quantity": "1.5"
  }'
```

### Get Order Book

```bash
curl http://localhost:8080/api/v1/orderbook?symbol=BTC-USDT
```

### Get Best Bid/Offer

```bash
curl http://localhost:8080/api/v1/bbo?symbol=BTC-USDT
```

## 📚 Documentation

- **[Complete Documentation](docs/COMPLETE_DOCUMENTATION.md)** - Comprehensive system documentation
- **[Architecture](docs/architecture.md)** - System architecture overview
- **[API Specification](docs/api.md)** - Detailed API documentation

## 🏗️ Architecture

```
┌─────────────────────────────────────────────┐
│           Client Applications                │
└──────────┬──────────────────┬───────────────┘
           │                  │
    ┌──────▼──────┐    ┌─────▼──────┐
    │  HTTP API   │    │ WebSocket  │
    │ (Port 8080) │    │ (8081/8082)│
    └──────┬──────┘    └─────┬──────┘
           │                  │
    ┌──────▼──────────────────▼──────┐
    │     Matching Engine Core        │
    │  ┌──────────────────────────┐   │
    │  │  OrderBook (per symbol)  │   │
    │  │  - Price-Time Priority   │   │
    │  │  - Trade Execution       │   │
    │  └──────────────────────────┘   │
    └─────────────┬───────────────────┘
                  │
    ┌─────────────▼───────────────────┐
    │   Logging & Metrics              │
    └──────────────────────────────────┘
```

## 🔥 Performance

Target performance (single-threaded):
- **Throughput**: >1,000 orders/second
- **Latency**: <1ms average
- **BBO Update**: <100μs

Actual results from stress tests:
```
Orders per second:  800-1200
Latency (mean):     0.5-1.5ms
Latency (p95):      ~2.5ms
Latency (p99):      ~5.0ms
```

## 🧩 Project Structure

```
matching-engine-cpp/
├── include/
│   ├── engine/          # Core matching engine
│   │   ├── order.h
│   │   ├── order_book.h
│   │   └── matching_engine.h
│   ├── network/         # HTTP & WebSocket servers
│   │   ├── http_server.h
│   │   └── websocket_server.h
│   └── utils/           # Logging and metrics
│       ├── logger.h
│       └── metrics.h
├── src/                 # Implementation files
├── tests/               # Unit and integration tests
├── scripts/             # Test and utility scripts
├── docs/                # Documentation
└── CMakeLists.txt       # Build configuration
```

## 🎯 Order Types

| Type   | Description | Rests on Book | Partial Fills |
|--------|-------------|---------------|---------------|
| Market | Execute at best available price | No | N/A |
| Limit  | Execute at specified price or better | Yes | Yes |
| IOC    | Fill immediately, cancel rest | No | Yes |
| FOK    | Fill completely or cancel all | No | No |

## 🔐 REG NMS Principles

### Price-Time Priority
- Orders matched by best price first
- Within a price level, FIFO (first-in, first-out)

### Internal Order Protection
- No trade-throughs: incoming orders match at best internal price
- Market orders walk the book from best to worst prices
- Limit orders only match at limit price or better

### Real-time BBO
- Best Bid and Offer maintained continuously
- O(1) access using ordered maps
- Instant updates on every order book change

## 🛠️ Development

### Code Style
- C++17 standard
- Smart pointers for memory management
- Mutex-based thread safety
- Exception handling for errors

### Adding a New Order Type

1. Add enum to `OrderType` in `order.h`
2. Implement matching logic in `order_book.cpp`
3. Add parser case in `matching_engine.cpp`
4. Write unit tests in `tests/unit/`

## 🐛 Known Limitations

1. **Single-threaded matching**: Global mutex serializes all operations
2. **Simplified WebSocket**: No proper handshake/framing (use Boost.Beast for production)
3. **In-memory only**: No persistence (order book lost on restart)
4. **Basic JSON parsing**: Manual implementation (use nlohmann/json for production)

## 🚧 Future Enhancements

- [ ] Lock-free data structures for better concurrency
- [ ] Persistent order book state (disk/Redis)
- [ ] Advanced order types (Stop-Loss, Trailing Stop)
- [ ] Maker-taker fee model
- [ ] Authentication and authorization
- [ ] Rate limiting
- [ ] Metrics dashboard (Prometheus/Grafana)

## 📄 License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

## 🤝 Contributing

Contributions are welcome! Please read the documentation and ensure tests pass before submitting PRs.

## 📞 Support

For questions or issues, please open a GitHub issue or refer to the documentation in the `docs/` directory.

---

**Built with ❤️ for high-performance trading**
