from engine.engine import MatchingEngine


def test_price_time_priority_and_internal_protection():
    eng = MatchingEngine()
    # seed asks: two orders at 100, order A then B
    eng.submit("BTC-USDT", "sell", "limit", 5, 100)
    eng.submit("BTC-USDT", "sell", "limit", 7, 100)
    # taker buy 10 at 101 should fill 5 from A then 5 from B at 100
    trades = eng.submit("BTC-USDT", "buy", "limit", 10, 101)
    assert sum(t.quantity for t in trades) == 10
    assert trades[0].price == 100
    assert trades[0].quantity == 5
    assert trades[1].price == 100
    assert trades[1].quantity == 5


def test_ioc_cancels_remainder():
    eng = MatchingEngine()
    eng.submit("BTC-USDT", "sell", "limit", 5, 100)
    # IOC buy 10@100 fills 5, drops 5
    trades = eng.submit("BTC-USDT", "buy", "ioc", 10, 100)
    assert sum(t.quantity for t in trades) == 5
    depth = eng.depth("BTC-USDT")
    # no resting buy remainder
    assert len(depth["bids"]) == 0


def test_fok_all_or_nothing():
    eng = MatchingEngine()
    eng.submit("BTC-USDT", "sell", "limit", 5, 100)
    # FOK buy 10@100 cannot fully fill -> no trade
    trades = eng.submit("BTC-USDT", "buy", "fok", 10, 100)
    assert trades == []


def test_market_order_crosses_best_only():
    eng = MatchingEngine()
    eng.submit("BTC-USDT", "sell", "limit", 3, 99)
    eng.submit("BTC-USDT", "sell", "limit", 3, 100)
    trades = eng.submit("BTC-USDT", "buy", "market", 4)
    # fills 3 at 99 and 1 at 100
    assert [t.price for t in trades] == [99, 100]
    assert sum(t.quantity for t in trades) == 4
