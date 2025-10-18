#!/bin/bash

# Run unit tests
echo "Running unit tests..."
cd ../tests/unit
for test in *.cpp; do
    echo "Compiling $test..."
    g++ -o "${test%.cpp}.out" "$test" -I ../../include
    echo "Running ${test%.cpp}.out..."
    ./"${test%.cpp}.out"
done

# Run integration tests
echo "Running integration tests..."
cd ../integration
for test in *.cpp; do
    echo "Compiling $test..."
    g++ -o "${test%.cpp}.out" "$test" -I ../../include
    echo "Running ${test%.cpp}.out..."
    ./"${test%.cpp}.out"
done

echo "All tests completed."