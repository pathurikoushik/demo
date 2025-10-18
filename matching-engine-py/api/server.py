from __future__ import annotations
import asyncio
from datetime import datetime, timezone
from typing import Dict, List

from fastapi import FastAPI, WebSocket, WebSocketDisconnect, HTTPException
from pydantic import BaseModel, Field

from engine.engine import MatchingEngine


app = FastAPI(title="Crypto Matching Engine")
engine = MatchingEngine()


class OrderIn(BaseModel):
    symbol: str = Field(..., examples=["BTC-USDT"]) 
    order_type: str = Field(..., pattern="^(market|limit|ioc|fok)$")
    side: str = Field(..., pattern="^(buy|sell)$")
    quantity: int = Field(..., gt=0)
    price: float | None = Field(None, gt=0)


class CancelIn(BaseModel):
    order_id: str


# In-memory groups
trade_ws: List[WebSocket] = []
book_ws: Dict[str, List[WebSocket]] = {}


def iso_now() -> str:
    return datetime.now(timezone.utc).isoformat()


@app.post("/api/v1/order")
async def submit_order(order: OrderIn):
    try:
        trades = engine.submit(
            symbol=order.symbol,
            side=order.side,
            type_=order.order_type,
            quantity=order.quantity,
            price=order.price,
        )
    except ValueError as e:
        raise HTTPException(status_code=400, detail=str(e))

    # format executions
    out = []
    for t in trades:
        out.append({
            "timestamp": iso_now(),
            "symbol": t.symbol,
            "trade_id": t.trade_id,
            "price": f"{t.price:.8f}",
            "quantity": t.quantity,
            "aggressor_side": t.aggressor_side,
            "maker_order_id": t.maker_order_id,
            "taker_order_id": t.taker_order_id,
        })
    return {"status": "success", "executions": out}


@app.get("/api/v1/depth")
async def get_depth(symbol: str, depth: int = 10):
    return engine.depth(symbol, depth)


@app.websocket("/ws/trades")
async def ws_trades(ws: WebSocket):
    await ws.accept()
    trade_ws.append(ws)
    try:
        while True:
            await ws.receive_text()  # keep alive / simple echo for pings
    except WebSocketDisconnect:
        trade_ws.remove(ws)


@app.websocket("/ws/book")
async def ws_book(ws: WebSocket):
    await ws.accept()
    # client should send {symbol}
    try:
        msg = await ws.receive_json()
        symbol = msg.get("symbol")
        if not symbol:
            await ws.close(code=1008)
            return
        book_ws.setdefault(symbol, []).append(ws)
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        for lst in book_ws.values():
            if ws in lst:
                lst.remove(ws)
                break


# wire engine events to websockets

def _trade_handler(t):
    payload = {
        "timestamp": iso_now(),
        "symbol": t.symbol,
        "trade_id": t.trade_id,
        "price": f"{t.price:.8f}",
        "quantity": t.quantity,
        "aggressor_side": t.aggressor_side,
        "maker_order_id": t.maker_order_id,
        "taker_order_id": t.taker_order_id,
    }
    for ws in list(trade_ws):
        asyncio.create_task(ws.send_json(payload))


def _bbo_handler(symbol: str, bid: float, ask: float):
    payload = {
        "timestamp": iso_now(),
        "symbol": symbol,
        "bids": engine.depth(symbol, 10)["bids"],
        "asks": engine.depth(symbol, 10)["asks"],
    }
    for ws in list(book_ws.get(symbol, [])):
        asyncio.create_task(ws.send_json(payload))


engine.on_trade(_trade_handler)
engine.on_bbo(_bbo_handler)
