#!/usr/bin/env python3
"""
Test client for the Cryptocurrency Matching Engine
Demonstrates order submission and market data retrieval
"""

import requests
import json
import time
import uuid
from datetime import datetime

BASE_URL = "http://localhost:8080"

def generate_order_id():
    """Generate unique order ID"""
    return f"ORD-{uuid.uuid4().hex[:12].upper()}"

def submit_order(symbol, order_type, side, quantity, price=None):
    """Submit an order to the matching engine"""
    order_data = {
        "order_id": generate_order_id(),
        "symbol": symbol,
        "type": order_type,
        "side": side,
        "quantity": str(quantity)
    }
    
    if price is not None:
        order_data["price"] = str(price)
    
    print(f"\n[{datetime.now().strftime('%H:%M:%S.%f')[:-3]}] Submitting {side.upper()} {order_type.upper()} order:")
    print(f"  Symbol: {symbol}")
    print(f"  Quantity: {quantity}")
    if price:
        print(f"  Price: {price}")
    
    try:
        response = requests.post(f"{BASE_URL}/api/v1/order", 
                                json=order_data,
                                headers={"Content-Type": "application/json"})
        
        if response.status_code == 200:
            result = response.json()
            print(f"  ✓ Order submitted: {result.get('order_id')}")
            
            trades = result.get('trades', [])
            if trades:
                print(f"  ✓ Generated {len(trades)} trade(s):")
                for trade in trades:
                    print(f"    - Trade ID: {trade['trade_id']}")
                    print(f"      Price: {trade['price']}, Qty: {trade['quantity']}")
            else:
                print(f"  → Order resting on book (no immediate match)")
            
            return result
        else:
            print(f"  ✗ Error: {response.status_code} - {response.text}")
            return None
            
    except Exception as e:
        print(f"  ✗ Exception: {e}")
        return None

def get_orderbook(symbol):
    """Get current order book snapshot"""
    try:
        response = requests.get(f"{BASE_URL}/api/v1/orderbook?symbol={symbol}")
        
        if response.status_code == 200:
            return response.json()
        else:
            print(f"Error getting orderbook: {response.status_code}")
            return None
            
    except Exception as e:
        print(f"Exception getting orderbook: {e}")
        return None

def get_bbo(symbol):
    """Get Best Bid and Offer"""
    try:
        response = requests.get(f"{BASE_URL}/api/v1/bbo?symbol={symbol}")
        
        if response.status_code == 200:
            return response.json()
        else:
            print(f"Error getting BBO: {response.status_code}")
            return None
            
    except Exception as e:
        print(f"Exception getting BBO: {e}")
        return None

def display_orderbook(orderbook):
    """Display order book in a nice format"""
    if not orderbook:
        return
    
    print(f"\n{'='*60}")
    print(f"Order Book: {orderbook['symbol']}")
    print(f"Timestamp: {orderbook['timestamp']}")
    print(f"{'='*60}")
    
    asks = orderbook.get('asks', [])
    bids = orderbook.get('bids', [])
    
    print("\n  ASKS (Sell Orders):")
    if asks:
        for price, qty in reversed(asks[:5]):  # Show top 5
            print(f"    {float(price):>12.2f}  |  {float(qty):>10.4f}")
    else:
        print("    (empty)")
    
    print(f"\n  {'-'*40}")
    
    print("\n  BIDS (Buy Orders):")
    if bids:
        for price, qty in bids[:5]:  # Show top 5
            print(f"    {float(price):>12.2f}  |  {float(qty):>10.4f}")
    else:
        print("    (empty)")
    
    print(f"\n{'='*60}\n")

def demo_scenario_1():
    """Demo: Basic limit order matching"""
    print("\n" + "="*60)
    print("DEMO SCENARIO 1: Basic Limit Order Matching")
    print("="*60)
    
    symbol = "BTC-USDT"
    
    # Submit sell orders
    submit_order(symbol, "limit", "sell", 0.5, 50000.00)
    time.sleep(0.5)
    
    submit_order(symbol, "limit", "sell", 0.3, 50050.00)
    time.sleep(0.5)
    
    submit_order(symbol, "limit", "sell", 1.0, 50100.00)
    time.sleep(0.5)
    
    # Submit buy orders (lower than asks, so they rest)
    submit_order(symbol, "limit", "buy", 0.8, 49900.00)
    time.sleep(0.5)
    
    submit_order(symbol, "limit", "buy", 0.5, 49850.00)
    time.sleep(0.5)
    
    # Display order book
    orderbook = get_orderbook(symbol)
    display_orderbook(orderbook)
    
    # Now submit a matching order
    print("\nSubmitting aggressive buy order that will match...")
    submit_order(symbol, "limit", "buy", 0.7, 50050.00)
    time.sleep(0.5)
    
    # Display updated order book
    orderbook = get_orderbook(symbol)
    display_orderbook(orderbook)

def demo_scenario_2():
    """Demo: Market orders"""
    print("\n" + "="*60)
    print("DEMO SCENARIO 2: Market Orders")
    print("="*60)
    
    symbol = "ETH-USDT"
    
    # Build the order book
    submit_order(symbol, "limit", "sell", 5.0, 3000.00)
    submit_order(symbol, "limit", "sell", 3.0, 3010.00)
    submit_order(symbol, "limit", "buy", 4.0, 2990.00)
    submit_order(symbol, "limit", "buy", 2.0, 2980.00)
    
    time.sleep(0.5)
    
    orderbook = get_orderbook(symbol)
    display_orderbook(orderbook)
    
    # Submit market buy order
    print("\nSubmitting market buy order...")
    submit_order(symbol, "market", "buy", 4.0)
    
    time.sleep(0.5)
    
    orderbook = get_orderbook(symbol)
    display_orderbook(orderbook)

def demo_scenario_3():
    """Demo: IOC and FOK orders"""
    print("\n" + "="*60)
    print("DEMO SCENARIO 3: IOC and FOK Orders")
    print("="*60)
    
    symbol = "SOL-USDT"
    
    # Build the order book
    submit_order(symbol, "limit", "sell", 10.0, 100.00)
    submit_order(symbol, "limit", "sell", 5.0, 100.50)
    
    time.sleep(0.5)
    
    orderbook = get_orderbook(symbol)
    display_orderbook(orderbook)
    
    # IOC order - partial fill accepted
    print("\nSubmitting IOC order (will partially fill)...")
    submit_order(symbol, "ioc", "buy", 20.0, 100.50)
    
    time.sleep(0.5)
    
    # FOK order - must fill completely or cancel
    print("\nSubmitting FOK order (will cancel if can't fill completely)...")
    submit_order(symbol, "fok", "buy", 20.0, 100.50)
    
    time.sleep(0.5)
    
    orderbook = get_orderbook(symbol)
    display_orderbook(orderbook)

def main():
    print("\n" + "="*60)
    print("  Cryptocurrency Matching Engine - Test Client")
    print("="*60)
    
    # Check if server is running
    try:
        response = requests.get(f"{BASE_URL}/health", timeout=2)
        if response.status_code == 200:
            print("✓ Server is running")
        else:
            print("✗ Server returned unexpected status")
            return
    except Exception as e:
        print(f"✗ Cannot connect to server at {BASE_URL}")
        print(f"  Make sure the matching engine is running")
        return
    
    # Run demo scenarios
    try:
        demo_scenario_1()
        time.sleep(2)
        
        demo_scenario_2()
        time.sleep(2)
        
        demo_scenario_3()
        
    except KeyboardInterrupt:
        print("\n\nTest interrupted by user")
    
    print("\n" + "="*60)
    print("Test completed!")
    print("="*60 + "\n")

if __name__ == "__main__":
    main()
