### REST
- POST `/api/v1/order`
  - body: { symbol, order_type: market|limit|ioc|fok, side: buy|sell, quantity: int, price?: float }
  - response: { status, executions: [Trade] }
- GET `/api/v1/depth?symbol=BTC-USDT&depth=10`
  - response: { symbol, bids: [[price, qty]...], asks: [[price, qty]...] }

### WebSocket
- `/ws/trades`: push Trade executions as they occur
- `/ws/book`: send {symbol} after connect, receives L2 updates ({timestamp, symbol, bids, asks})

Trade example:
{
  "timestamp": "YYYY-MM-DDTHH:MM:SS.ssssssZ",
  "symbol": "BTC-USDT",
  "trade_id": "symbol-T123",
  "price": "execution_price",
  "quantity": 1,
  "aggressor_side": "buy",
  "maker_order_id": "...",
  "taker_order_id": "..."
}
