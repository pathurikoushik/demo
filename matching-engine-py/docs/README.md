## Matching Engine (Python)

- Start server: `./scripts/run_server.sh`
- REST: POST `/api/v1/order` with JSON: `{symbol, order_type, side, quantity, price?}`
- WS Trades: connect to `/ws/trades`
- WS Book: connect to `/ws/book`, send `{ "symbol": "BTC-USDT" }` after connect
- Depth: GET `/api/v1/depth?symbol=BTC-USDT&depth=10`

### Notes
- Price-time priority (FIFO within level) enforced
- Internal protection: marketable orders hit best level(s) only, no trade-through
- Types: market, limit, ioc, fok
- Unit tests: `PYTHONPATH=matching-engine-py pytest -q matching-engine-py/tests/test_engine.py`
