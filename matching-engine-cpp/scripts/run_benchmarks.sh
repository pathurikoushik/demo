#!/bin/bash

# This script executes the benchmarking tests for the matching engine.

# Navigate to the benchmarks directory
cd "$(dirname "$0")/../benchmarks"

# Compile the benchmark code
g++ -o latency_bench latency_bench.cpp -I ../include

# Run the benchmark
./latency_bench

# Clean up
rm latency_bench