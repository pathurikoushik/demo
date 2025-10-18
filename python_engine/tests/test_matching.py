from __future__ import annotations

import asyncio
import pytest

from app.common.types import OrderType, Side
from app.engine.order import Order
from app.engine.matching_engine import MatchingEngine


@pytest.mark.asyncio
async def test_limit_cross_match_fifo():
    eng = MatchingEngine()
    # Two resting asks at same price, ensure FIFO
    a1 = Order(order_id="A1", symbol="BTC-USDT", side=Side.sell, order_type=OrderType.limit, quantity=1, price=100)
    a2 = Order(order_id="A2", symbol="BTC-USDT", side=Side.sell, order_type=OrderType.limit, quantity=1, price=100)
    eng.submit(a1)
    eng.submit(a2)

    b = Order(order_id="B", symbol="BTC-USDT", side=Side.buy, order_type=OrderType.limit, quantity=1.5, price=101)
    trades = eng.submit(b)
    assert len(trades) == 1
    assert trades[0].maker_order_id == "A1"
    assert trades[0].price == 100

    # Remaining 0.5 should rest in bids at 101
    snap = eng.l2_snapshot("BTC-USDT", depth=5)
    assert snap.bids and snap.bids[0].price == 101 and snap.bids[0].quantity == 0.5


@pytest.mark.asyncio
async def test_market_consumes_bbo_then_stops():
    eng = MatchingEngine()
    eng.submit(Order(order_id="S1", symbol="BTC-USDT", side=Side.sell, order_type=OrderType.limit, quantity=1, price=100))
    eng.submit(Order(order_id="S2", symbol="BTC-USDT", side=Side.sell, order_type=OrderType.limit, quantity=1, price=101))

    m = Order(order_id="MB", symbol="BTC-USDT", side=Side.buy, order_type=OrderType.market, quantity=1.5)
    trades = eng.submit(m)
    assert sum(t.quantity for t in trades) == 1.5
    assert all(t.price in (100, 101) for t in trades)


@pytest.mark.asyncio
async def test_ioc_does_not_rest():
    eng = MatchingEngine()
    eng.submit(Order(order_id="S1", symbol="BTC-USDT", side=Side.sell, order_type=OrderType.limit, quantity=1, price=100))
    ioc = Order(order_id="B1", symbol="BTC-USDT", side=Side.buy, order_type=OrderType.ioc, quantity=2, price=100)
    trades = eng.submit(ioc)
    assert sum(t.quantity for t in trades) == 1
    snap = eng.l2_snapshot("BTC-USDT")
    assert not snap.bids  # no resting remainder


@pytest.mark.asyncio
async def test_fok_all_or_none():
    eng = MatchingEngine()
    eng.submit(Order(order_id="S1", symbol="BTC-USDT", side=Side.sell, order_type=OrderType.limit, quantity=1, price=100))
    fok = Order(order_id="B1", symbol="BTC-USDT", side=Side.buy, order_type=OrderType.fok, quantity=2, price=100)
    trades = eng.submit(fok)
    assert trades == []
    snap = eng.l2_snapshot("BTC-USDT")
    assert snap.asks and snap.asks[0].quantity == 1
