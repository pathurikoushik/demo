from __future__ import annotations
from dataclasses import dataclass
from collections import deque
from typing import Deque, Dict, List, Optional, Tuple


@dataclass
class Order:
    order_id: str
    symbol: str
    side: str  # "buy" or "sell"
    type: str  # "limit"|"market"|"ioc"|"fok"
    price: float
    quantity: int
    remaining: int
    arrival_seq: int

    def __post_init__(self) -> None:
        if self.remaining == 0:
            self.remaining = self.quantity


@dataclass
class Trade:
    trade_id: str
    symbol: str
    price: float
    quantity: int
    aggressor_side: str
    maker_order_id: str
    taker_order_id: str
    seq: int


class PriceLevel:
    def __init__(self) -> None:
        self.order_ids: Deque[str] = deque()
        self.total_qty: int = 0


class OrderBook:
    def __init__(self) -> None:
        # bids: highest price first; asks: lowest price first
        self.bids: Dict[float, PriceLevel] = {}
        self.asks: Dict[float, PriceLevel] = {}
        self.orders: Dict[str, Order] = {}

    def add(self, order: Order) -> bool:
        if order.order_id in self.orders:
            return False
        levels = self.bids if order.side == "buy" else self.asks
        lvl = levels.setdefault(order.price, PriceLevel())
        lvl.order_ids.append(order.order_id)
        lvl.total_qty += order.remaining
        self.orders[order.order_id] = order
        return True

    def cancel(self, order_id: str) -> bool:
        ord_ = self.orders.pop(order_id, None)
        if not ord_:
            return False
        levels = self.bids if ord_.side == "buy" else self.asks
        lvl = levels.get(ord_.price)
        if lvl:
            try:
                lvl.order_ids.remove(order_id)
            except ValueError:
                pass
            lvl.total_qty -= ord_.remaining
            if not lvl.order_ids:
                levels.pop(ord_.price, None)
        return True

    def apply_fill(self, order_id: str, qty: int) -> Tuple[bool, bool]:
        ord_ = self.orders.get(order_id)
        if not ord_ or qty <= 0:
            return False, False
        applied = min(qty, ord_.remaining)
        ord_.remaining -= applied
        levels = self.bids if ord_.side == "buy" else self.asks
        lvl = levels.get(ord_.price)
        if lvl:
            lvl.total_qty -= applied
            if lvl.total_qty <= 0:
                levels.pop(ord_.price, None)
        removed = ord_.remaining == 0
        if removed:
            self.cancel(order_id)
        return True, removed

    def bbo(self) -> Tuple[float, float]:
        best_bid = max(self.bids.keys()) if self.bids else 0.0
        best_ask = min(self.asks.keys()) if self.asks else 0.0
        return best_bid, best_ask

    def top(self, side: str, depth: int) -> List[Tuple[float, int]]:
        levels = self.bids if side == "buy" else self.asks
        prices = sorted(levels.keys(), reverse=(side == "buy"))
        out: List[Tuple[float, int]] = []
        for p in prices[:depth]:
            out.append((p, levels[p].total_qty))
        return out
