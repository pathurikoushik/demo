Crypto Matching Engine (Python)

Quickstart

- Install deps:
  - python -m venv .venv && source .venv/bin/activate
  - pip install -r requirements.txt
- Run dev server:
  - ./scripts/dev.sh

HTTP API

- POST /api/v1/order
- POST /api/v1/order/cancel
- GET  /api/v1/order_book?symbol=BTC-USDT&depth=10
- WS   /ws/book
- WS   /ws/trades
