from __future__ import annotations

from typing import Deque, Dict, Iterable, List, Optional, Tuple
from collections import deque

from app.engine.order import Order
from app.engine.order_book import OrderBook
from app.common.types import Side, OrderType, TradeExecution, BookSnapshot, L2Level, utc_now_iso, new_trade_id


class MatchingEngine:
    def __init__(self) -> None:
        self.books: Dict[str, OrderBook] = {}
        self.trade_subscribers: List[Deque[TradeExecution]] = []
        self.book_subscribers: List[Deque[BookSnapshot]] = []

    def get_book(self, symbol: str) -> OrderBook:
        if symbol not in self.books:
            self.books[symbol] = OrderBook(symbol)
        return self.books[symbol]

    def submit(self, order: Order) -> List[TradeExecution]:
        book = self.get_book(order.symbol)

        # FOK pre-check: ensure full fill available across levels without crossing internal BBO worse prices
        if order.order_type == OrderType.fok:
            if not self._can_fully_fill(book, order):
                return []

        trades: List[TradeExecution] = []
        if order.order_type in (OrderType.market, OrderType.ioc, OrderType.fok):
            trades = self._match_aggress(order, book)
            if order.order_type == OrderType.ioc or order.order_type == OrderType.fok:
                # any remainder is cancelled by design
                order.remaining = 0.0
            else:
                # market remainder cannot rest
                order.remaining = 0.0
        else:  # limit resting order
            # try to cross first (marketable portion), then rest remainder
            trades = self._match_aggress(order, book)
            if order.remaining > 0.0:
                book.add(order)
        # disseminate
        if trades:
            self._publish_trades(trades)
        self._publish_book_snapshot(order.symbol)
        return trades

    def cancel(self, symbol: str, order_id: str) -> bool:
        book = self.get_book(symbol)
        ok = book.cancel(order_id)
        if ok:
            self._publish_book_snapshot(symbol)
        return ok

    def l2_snapshot(self, symbol: str, depth: int = 10) -> BookSnapshot:
        book = self.get_book(symbol)
        asks, bids = book.l2(depth)
        return BookSnapshot(timestamp=utc_now_iso(), symbol=symbol, asks=asks, bids=bids)

    # --- internal helpers ---

    def _can_fully_fill(self, book: OrderBook, order: Order) -> bool:
        needed = order.remaining
        if order.is_buy:
            # consume asks from best to worse up to limit price (if limit present)
            for lvl in book.asks.sorted_prices:
                if order.price is not None and lvl > order.price:
                    break
                qty = sum(o.remaining for o in book.asks.levels[lvl].orders)
                needed -= qty
                if needed <= 0:
                    return True
            return False
        else:
            for lvl in book.bids.sorted_prices:
                if order.price is not None and lvl < order.price:
                    break
                qty = sum(o.remaining for o in book.bids.levels[lvl].orders)
                needed -= qty
                if needed <= 0:
                    return True
            return False

    def _match_aggress(self, order: Order, book: OrderBook) -> List[TradeExecution]:
        trades: List[TradeExecution] = []
        if order.is_buy:
            # match against asks from best ask upwards; enforce price-time priority
            while order.remaining > 0:
                best_lvl = book.asks.best_level()
                if not best_lvl:
                    break
                if order.order_type != OrderType.market and order.price is not None and best_lvl.price > order.price:
                    break  # not marketable at this price
                # walk FIFO in level
                while order.remaining > 0 and best_lvl.orders:
                    maker = best_lvl.orders[0]
                    if maker.remaining <= 0:
                        best_lvl.orders.popleft()
                        continue
                    qty = min(order.remaining, maker.remaining)
                    maker.remaining -= qty
                    order.remaining -= qty
                    trades.append(
                        TradeExecution(
                            timestamp=utc_now_iso(),
                            symbol=order.symbol,
                            trade_id=new_trade_id(),
                            price=best_lvl.price,
                            quantity=qty,
                            aggressor_side=Side.buy,
                            maker_order_id=maker.order_id,
                            taker_order_id=order.order_id,
                        )
                    )
                    if maker.remaining <= 0:
                        best_lvl.orders.popleft()
                book.asks.remove_empty_head()
        else:
            # sell aggressing into bids, best bid downwards
            while order.remaining > 0:
                best_lvl = book.bids.best_level()
                if not best_lvl:
                    break
                if order.order_type != OrderType.market and order.price is not None and best_lvl.price < order.price:
                    break
                while order.remaining > 0 and best_lvl.orders:
                    maker = best_lvl.orders[0]
                    if maker.remaining <= 0:
                        best_lvl.orders.popleft()
                        continue
                    qty = min(order.remaining, maker.remaining)
                    maker.remaining -= qty
                    order.remaining -= qty
                    trades.append(
                        TradeExecution(
                            timestamp=utc_now_iso(),
                            symbol=order.symbol,
                            trade_id=new_trade_id(),
                            price=best_lvl.price,
                            quantity=qty,
                            aggressor_side=Side.sell,
                            maker_order_id=maker.order_id,
                            taker_order_id=order.order_id,
                        )
                    )
                    if maker.remaining <= 0:
                        best_lvl.orders.popleft()
                book.bids.remove_empty_head()
        return trades

    def _publish_trades(self, trades: List[TradeExecution]) -> None:
        for q in self.trade_subscribers:
            for t in trades:
                q.append(t)

    def _publish_book_snapshot(self, symbol: str) -> None:
        snap = self.l2_snapshot(symbol, depth=10)
        for q in self.book_subscribers:
            q.append(snap)

    # subscription API for WS layer
    def subscribe_trades(self) -> Deque[TradeExecution]:
        q: Deque[TradeExecution] = deque(maxlen=10000)
        self.trade_subscribers.append(q)
        return q

    def subscribe_books(self) -> Deque[BookSnapshot]:
        q: Deque[BookSnapshot] = deque(maxlen=1000)
        self.book_subscribers.append(q)
        return q
