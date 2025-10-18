#!/bin/bash

# Run script for Cryptocurrency Matching Engine

set -e

# Check if build exists
if [ ! -f "build/matching_engine" ]; then
    echo "Error: Executable not found!"
    echo "Please build first with: ./scripts/build.sh"
    exit 1
fi

echo "=========================================="
echo " Starting Crypto Matching Engine"
echo "=========================================="
echo ""

cd build
./matching_engine
