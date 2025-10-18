#!/usr/bin/env python3
"""
Stress test for the Cryptocurrency Matching Engine
Tests performance under high load
"""

import requests
import json
import time
import uuid
import concurrent.futures
import random
from datetime import datetime
import statistics

BASE_URL = "http://localhost:8080"

def generate_order_id():
    """Generate unique order ID"""
    return f"ORD-{uuid.uuid4().hex[:12].upper()}"

def submit_random_order():
    """Submit a random order"""
    symbols = ["BTC-USDT", "ETH-USDT", "SOL-USDT"]
    order_types = ["limit", "market", "ioc", "fok"]
    sides = ["buy", "sell"]
    
    symbol = random.choice(symbols)
    order_type = random.choice(order_types)
    side = random.choice(sides)
    
    base_price = {"BTC-USDT": 50000, "ETH-USDT": 3000, "SOL-USDT": 100}[symbol]
    price = base_price + random.uniform(-base_price*0.01, base_price*0.01)
    quantity = random.uniform(0.1, 2.0)
    
    order_data = {
        "order_id": generate_order_id(),
        "symbol": symbol,
        "type": order_type,
        "side": side,
        "quantity": str(quantity)
    }
    
    if order_type != "market":
        order_data["price"] = str(price)
    
    start_time = time.time()
    
    try:
        response = requests.post(f"{BASE_URL}/api/v1/order", 
                                json=order_data,
                                headers={"Content-Type": "application/json"},
                                timeout=5)
        
        latency = (time.time() - start_time) * 1000  # ms
        
        return {
            "success": response.status_code == 200,
            "latency": latency,
            "status_code": response.status_code
        }
        
    except Exception as e:
        latency = (time.time() - start_time) * 1000
        return {
            "success": False,
            "latency": latency,
            "error": str(e)
        }

def run_stress_test(num_orders=1000, concurrent_workers=10):
    """Run stress test with concurrent order submissions"""
    
    print(f"\n{'='*60}")
    print(f"Starting Stress Test")
    print(f"{'='*60}")
    print(f"Total orders: {num_orders}")
    print(f"Concurrent workers: {concurrent_workers}")
    print(f"{'='*60}\n")
    
    results = []
    start_time = time.time()
    
    with concurrent.futures.ThreadPoolExecutor(max_workers=concurrent_workers) as executor:
        futures = [executor.submit(submit_random_order) for _ in range(num_orders)]
        
        completed = 0
        for future in concurrent.futures.as_completed(futures):
            completed += 1
            result = future.result()
            results.append(result)
            
            if completed % 100 == 0:
                print(f"Progress: {completed}/{num_orders} orders submitted")
    
    total_time = time.time() - start_time
    
    # Analyze results
    successful = [r for r in results if r["success"]]
    failed = [r for r in results if not r["success"]]
    
    latencies = [r["latency"] for r in results]
    
    print(f"\n{'='*60}")
    print(f"Stress Test Results")
    print(f"{'='*60}")
    print(f"Total orders:        {num_orders}")
    print(f"Successful:          {len(successful)} ({len(successful)/num_orders*100:.1f}%)")
    print(f"Failed:              {len(failed)} ({len(failed)/num_orders*100:.1f}%)")
    print(f"\nPerformance Metrics:")
    print(f"Total time:          {total_time:.2f} seconds")
    print(f"Orders per second:   {num_orders/total_time:.2f}")
    print(f"\nLatency Statistics (ms):")
    print(f"  Mean:              {statistics.mean(latencies):.2f}")
    print(f"  Median:            {statistics.median(latencies):.2f}")
    print(f"  Min:               {min(latencies):.2f}")
    print(f"  Max:               {max(latencies):.2f}")
    print(f"  Std Dev:           {statistics.stdev(latencies):.2f}")
    
    # Percentiles
    sorted_latencies = sorted(latencies)
    p50 = sorted_latencies[int(len(sorted_latencies) * 0.50)]
    p95 = sorted_latencies[int(len(sorted_latencies) * 0.95)]
    p99 = sorted_latencies[int(len(sorted_latencies) * 0.99)]
    
    print(f"\nLatency Percentiles (ms):")
    print(f"  P50:               {p50:.2f}")
    print(f"  P95:               {p95:.2f}")
    print(f"  P99:               {p99:.2f}")
    print(f"{'='*60}\n")

def main():
    print("\n" + "="*60)
    print("  Cryptocurrency Matching Engine - Stress Test")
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
    
    # Run stress tests with increasing load
    try:
        print("\n--- Test 1: Warmup (100 orders, 5 workers) ---")
        run_stress_test(num_orders=100, concurrent_workers=5)
        time.sleep(2)
        
        print("\n--- Test 2: Medium load (500 orders, 10 workers) ---")
        run_stress_test(num_orders=500, concurrent_workers=10)
        time.sleep(2)
        
        print("\n--- Test 3: High load (1000 orders, 20 workers) ---")
        run_stress_test(num_orders=1000, concurrent_workers=20)
        
    except KeyboardInterrupt:
        print("\n\nStress test interrupted by user")
    
    print("\nStress test completed!")

if __name__ == "__main__":
    main()
