from __future__ import annotations

from dataclasses import dataclass, field
from typing import Optional
from datetime import datetime, timezone

from app.common.types import OrderType, Side


@dataclass
class Order:
    order_id: str
    symbol: str
    side: Side
    order_type: OrderType
    quantity: float
    price: Optional[float] = None
    timestamp: float = field(default_factory=lambda: datetime.now(timezone.utc).timestamp())

    remaining: float = field(init=False)

    def __post_init__(self) -> None:
        self.remaining = float(self.quantity)
        if self.order_type == OrderType.limit:
            if self.price is None:
                raise ValueError("price is required for limit orders")
        if self.quantity <= 0:
            raise ValueError("quantity must be positive")

    @property
    def is_buy(self) -> bool:
        return self.side == Side.buy

    @property
    def is_sell(self) -> bool:
        return self.side == Side.sell
