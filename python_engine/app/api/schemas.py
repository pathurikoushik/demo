from __future__ import annotations

from pydantic import BaseModel, Field
from typing import List, Optional

from app.common.types import OrderType, Side


class SubmitOrder(BaseModel):
    symbol: str
    order_type: OrderType
    side: Side
    quantity: float = Field(gt=0)
    price: Optional[float] = Field(default=None, gt=0)
    order_id: Optional[str] = None


class CancelOrder(BaseModel):
    symbol: str
    order_id: str


class L2LevelOut(BaseModel):
    price: float
    quantity: float


class BookSnapshotOut(BaseModel):
    timestamp: str
    symbol: str
    asks: List[L2LevelOut]
    bids: List[L2LevelOut]


class TradeOut(BaseModel):
    timestamp: str
    symbol: str
    trade_id: str
    price: float
    quantity: float
    aggressor_side: Side
    maker_order_id: str
    taker_order_id: str
