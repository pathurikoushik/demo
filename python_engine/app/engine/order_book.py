from __future__ import annotations

from dataclasses import dataclass
from typing import Deque, Dict, List, Optional, Tuple
from collections import deque

from app.engine.order import Order
from app.common.types import L2Level, BBO


@dataclass
class PriceLevel:
    price: float
    orders: Deque[Order]


class SideBook:
    def __init__(self, is_bid: bool) -> None:
        self.is_bid = is_bid
        self.levels: Dict[float, PriceLevel] = {}
        self.sorted_prices: List[float] = []  # descending for bids, ascending for asks

    def _sort(self) -> None:
        self.sorted_prices = sorted(self.levels.keys(), reverse=self.is_bid)

    def add(self, order: Order) -> None:
        lvl = self.levels.get(order.price)
        if lvl is None:
            lvl = PriceLevel(price=order.price, orders=deque())
            self.levels[order.price] = lvl
            self._sort()
        lvl.orders.append(order)  # FIFO

    def best_price(self) -> Optional[float]:
        if not self.sorted_prices:
            return None
        return self.sorted_prices[0]

    def best_level(self) -> Optional[PriceLevel]:
        bp = self.best_price()
        return self.levels.get(bp) if bp is not None else None

    def remove_empty_head(self) -> None:
        # Pop empty head levels
        while self.sorted_prices:
            head = self.sorted_prices[0]
            lvl = self.levels.get(head)
            if lvl and lvl.orders and sum(o.remaining for o in lvl.orders) > 0:
                return
            # drop level if no remaining qty
            if lvl:
                # keep any zero-remaining orders out
                lvl.orders = deque(o for o in lvl.orders if o.remaining > 0)
            if not lvl or not lvl.orders:
                self.levels.pop(head, None)
                self.sorted_prices.pop(0)
            else:
                return

    def aggregate_top(self, depth: int) -> List[L2Level]:
        out: List[L2Level] = []
        for price in self.sorted_prices[:depth]:
            lvl = self.levels[price]
            qty = sum(o.remaining for o in lvl.orders)
            if qty > 0:
                out.append(L2Level(price=price, quantity=qty))
        return out


class OrderBook:
    def __init__(self, symbol: str) -> None:
        self.symbol = symbol
        self.bids = SideBook(is_bid=True)
        self.asks = SideBook(is_bid=False)
        # map for cancels/modify
        self._id_to_order: Dict[str, Order] = {}

    def add(self, order: Order) -> None:
        if order.is_buy:
            self.bids.add(order)
        else:
            self.asks.add(order)
        self._id_to_order[order.order_id] = order

    def cancel(self, order_id: str) -> bool:
        order = self._id_to_order.pop(order_id, None)
        if not order:
            return False
        order.remaining = 0.0
        # levels will be cleaned lazily
        return True

    def bbo(self) -> BBO:
        bid_price = self.bids.best_price()
        ask_price = self.asks.best_price()
        has_bid = bid_price is not None
        has_ask = ask_price is not None
        bid_qty = 0.0
        ask_qty = 0.0
        if has_bid:
            lvl = self.bids.best_level()
            bid_qty = sum(o.remaining for o in (lvl.orders if lvl else []))
        if has_ask:
            lvl = self.asks.best_level()
            ask_qty = sum(o.remaining for o in (lvl.orders if lvl else []))
        return BBO(
            has_bid=has_bid,
            has_ask=has_ask,
            best_bid_price=bid_price or 0.0,
            best_bid_qty=bid_qty,
            best_ask_price=ask_price or 0.0,
            best_ask_qty=ask_qty,
        )

    def l2(self, depth: int = 10) -> Tuple[List[L2Level], List[L2Level]]:
        self.bids.remove_empty_head()
        self.asks.remove_empty_head()
        return (self.asks.aggregate_top(depth), self.bids.aggregate_top(depth))
