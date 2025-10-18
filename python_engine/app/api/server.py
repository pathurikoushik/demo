from __future__ import annotations

import asyncio
from collections import deque
from typing import Deque

from fastapi import FastAPI, WebSocket, WebSocketDisconnect

from app.api.schemas import SubmitOrder, CancelOrder, BookSnapshotOut, TradeOut
from app.common.types import OrderType, Side
from app.engine.order import Order
from app.engine.matching_engine import MatchingEngine


app = FastAPI(title="Crypto Matching Engine")
engine = MatchingEngine()


@app.post("/api/v1/order")
async def submit_order(req: SubmitOrder):
    order = Order(
        order_id=req.order_id or f"cli-{id(req)}",
        symbol=req.symbol,
        side=req.side,
        order_type=req.order_type,
        quantity=req.quantity,
        price=req.price,
    )
    trades = engine.submit(order)
    return {
        "status": "success",
        "order_id": order.order_id,
        "trades": [TradeOut.model_validate(t).model_dump() for t in trades],
    }


@app.post("/api/v1/order/cancel")
async def cancel_order(req: CancelOrder):
    ok = engine.cancel(req.symbol, req.order_id)
    return {"status": "success" if ok else "error"}


@app.get("/api/v1/order_book")
async def get_order_book(symbol: str, depth: int = 10):
    snap = engine.l2_snapshot(symbol, depth)
    return BookSnapshotOut.model_validate(snap)


@app.websocket("/ws/book")
async def ws_book(ws: WebSocket):
    await ws.accept()
    q = engine.subscribe_books()
    try:
        while True:
            # push if available else wait briefly
            if q:
                snap = q.popleft()
                await ws.send_json(BookSnapshotOut.model_validate(snap).model_dump())
            else:
                await asyncio.sleep(0.02)
    except WebSocketDisconnect:
        return


@app.websocket("/ws/trades")
async def ws_trades(ws: WebSocket):
    await ws.accept()
    q = engine.subscribe_trades()
    try:
        while True:
            if q:
                t = q.popleft()
                await ws.send_json(TradeOut.model_validate(t).model_dump())
            else:
                await asyncio.sleep(0.02)
    except WebSocketDisconnect:
        return
