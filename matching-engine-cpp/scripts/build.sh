#!/bin/bash

# Build script for Cryptocurrency Matching Engine

set -e

echo "=========================================="
echo " Building Crypto Matching Engine"
echo "=========================================="

# Create build directory if it doesn't exist
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

echo ""
echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

echo ""
echo "Building..."
make -j$(nproc)

echo ""
echo "=========================================="
echo " Build complete!"
echo "=========================================="
echo ""
echo "Executable: ./build/matching_engine"
echo ""
echo "To run the engine:"
echo "  cd build && ./matching_engine"
echo ""
echo "To run tests:"
echo "  cd build && make test"
echo ""
