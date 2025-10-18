from __future__ import annotations
import itertools
from typing import Callable, Dict, List, Tuple
from .order_book import OrderBook, Order, Trade


class MatchingEngine:
    def __init__(self) -> None:
        self.books: Dict[str, OrderBook] = {}
        self._arrival_seq = itertools.count(1)
        self._trade_seq = itertools.count(1)
        self.trade_handlers: List[Callable[[Trade], None]] = []
        self.bbo_handlers: List[Callable[[str, float, float], None]] = []

    def on_trade(self, handler: Callable[[Trade], None]) -> None:
        self.trade_handlers.append(handler)

    def on_bbo(self, handler: Callable[[str, float, float], None]) -> None:
        self.bbo_handlers.append(handler)

    def _emit_trade(self, t: Trade) -> None:
        for h in self.trade_handlers:
            h(t)

    def _emit_bbo(self, symbol: str, old_bbo: Tuple[float, float]) -> None:
        b = self.books[symbol]
        new_bbo = b.bbo()
        if new_bbo != old_bbo:
            for h in self.bbo_handlers:
                h(symbol, *new_bbo)

    def submit(self, symbol: str, side: str, type_: str, quantity: int, price: float | None = None) -> List[Trade]:
        if side not in ("buy", "sell"):
            raise ValueError("side must be 'buy' or 'sell'")
        if type_ not in ("market", "limit", "ioc", "fok"):
            raise ValueError("invalid order type")
        if type_ != "market" and (price is None or price <= 0):
            raise ValueError("price required for non-market orders")
        if quantity <= 0:
            raise ValueError("quantity must be positive")

        book = self.books.setdefault(symbol, OrderBook())
        old_bbo = book.bbo()
        order = Order(
            order_id=f"{symbol}-{next(self._arrival_seq)}",
            symbol=symbol,
            side=side,
            type=type_,
            price=price or 0.0,
            quantity=quantity,
            remaining=quantity,
            arrival_seq=0,
        )

        trades: List[Trade] = []

        # FOK pre-check: verify full fill is possible at acceptable prices
        if type_ == "fok":
            need = quantity
            if side == "buy":
                bidsum = 0
                levels = sorted(book.asks.items(), key=lambda x: x[0])
                for p, lvl in levels:
                    if price is not None and p > price:
                        break
                    bidsum += lvl.total_qty
                    if bidsum >= need:
                        break
                if bidsum < need:
                    return []
            else:
                asksum = 0
                levels = sorted(book.bids.items(), key=lambda x: -x[0])
                for p, lvl in levels:
                    if price is not None and p < price:
                        break
                    asksum += lvl.total_qty
                    if asksum >= need:
                        break
                if asksum < need:
                    return []

        def make_trade(maker_id: str, exec_price: float, qty: int) -> Trade:
            seq = next(self._trade_seq)
            return Trade(
                trade_id=f"{symbol}-T{seq}",
                symbol=symbol,
                price=exec_price,
                quantity=qty,
                aggressor_side=side,
                maker_order_id=maker_id,
                taker_order_id=order.order_id,
                seq=seq,
            )

        while order.remaining > 0:
            best_bid, best_ask = book.bbo()
            if side == "buy":
                if best_ask <= 0:
                    break
                if type_ != "market" and price is not None and best_ask > price:
                    break
                # Walk level FIFO
                level_price = best_ask
                lvl = book.asks.get(level_price)
                if not lvl:
                    break
                # Snapshot order ids to avoid mutation during iteration
                ids = list(lvl.order_ids)
                for maker_id in ids:
                    maker = book.orders.get(maker_id)
                    if not maker or maker.remaining <= 0:
                        continue
                    qty = min(order.remaining, maker.remaining)
                    trade = make_trade(maker_id, level_price, qty)
                    trades.append(trade)
                    self._emit_trade(trade)
                    book.apply_fill(maker_id, qty)
                    order.remaining -= qty
                    if order.remaining == 0:
                        break
            else:
                if best_bid <= 0:
                    break
                if type_ != "market" and price is not None and best_bid < price:
                    break
                level_price = best_bid
                lvl = book.bids.get(level_price)
                if not lvl:
                    break
                ids = list(lvl.order_ids)
                for maker_id in ids:
                    maker = book.orders.get(maker_id)
                    if not maker or maker.remaining <= 0:
                        continue
                    qty = min(order.remaining, maker.remaining)
                    trade = make_trade(maker_id, level_price, qty)
                    trades.append(trade)
                    self._emit_trade(trade)
                    book.apply_fill(maker_id, qty)
                    order.remaining -= qty
                    if order.remaining == 0:
                        break
            # continue loop if still marketable
            nbid, nask = book.bbo()
            if side == "buy":
                if nask <= 0 or (type_ != "market" and price is not None and nask > price):
                    break
            else:
                if nbid <= 0 or (type_ != "market" and price is not None and nbid < price):
                    break

        if order.remaining > 0:
            if type_ == "limit":
                book.add(order)
            # IOC remainder is canceled; MARKET remainder drops; FOK already pre-checked

        self._emit_bbo(symbol, old_bbo)
        return trades

    def depth(self, symbol: str, depth: int = 10) -> dict:
        b = self.books.setdefault(symbol, OrderBook())
        bids = b.top("buy", depth)
        asks = b.top("sell", depth)
        return {
            "symbol": symbol,
            "bids": [[f"{p:.8f}", q] for p, q in bids],
            "asks": [[f"{p:.8f}", q] for p, q in asks],
        }
