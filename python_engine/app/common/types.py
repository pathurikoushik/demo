from __future__ import annotations

from dataclasses import dataclass
from enum import Enum
from typing import List
from datetime import datetime, timezone
import uuid


class OrderType(str, Enum):
    limit = "limit"
    market = "market"
    ioc = "ioc"
    fok = "fok"


class Side(str, Enum):
    buy = "buy"
    sell = "sell"


@dataclass
class BBO:
    has_bid: bool
    has_ask: bool
    best_bid_price: float
    best_bid_qty: float
    best_ask_price: float
    best_ask_qty: float


@dataclass
class L2Level:
    price: float
    quantity: float


@dataclass
class BookSnapshot:
    timestamp: str
    symbol: str
    asks: List[L2Level]
    bids: List[L2Level]


@dataclass
class TradeExecution:
    timestamp: str
    symbol: str
    trade_id: str
    price: float
    quantity: float
    aggressor_side: Side
    maker_order_id: str
    taker_order_id: str


def utc_now_iso() -> str:
    return datetime.now(timezone.utc).isoformat()


def new_trade_id() -> str:
    return uuid.uuid4().hex
