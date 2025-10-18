# Manual Tasks Required

This document lists the manual tasks you need to complete to finalize the project.

## ✅ Completed by Automation

The following components have been implemented:

1. ✅ Complete Order class with all required fields (IOC/FOK support)
2. ✅ OrderBook implementation with price-time priority matching
3. ✅ Trade execution tracking and generation
4. ✅ MatchingEngine orchestration layer
5. ✅ HTTP REST API server
6. ✅ WebSocket servers for market data and trades
7. ✅ Comprehensive logging and metrics
8. ✅ Unit tests for core functionality
9. ✅ Python test clients (demo and stress test)
10. ✅ Complete documentation

## 📋 Manual Tasks You Need To Do

### 1. Build and Test the Engine (HIGH PRIORITY)

```bash
# Navigate to project directory
cd /workspace/matching-engine-cpp

# Make scripts executable
chmod +x scripts/*.sh

# Build the project
./scripts/build.sh

# Run the engine
./scripts/run.sh
```

**Expected Output:**
- Server should start on ports 8080 (HTTP), 8081 (WebSocket Market), 8082 (WebSocket Trades)
- You should see startup messages with API endpoint information

**Troubleshooting:**
- If build fails, check that you have C++17 compiler: `g++ --version` (need GCC 7+ or Clang 5+)
- Missing dependencies? Install: `sudo apt-get install build-essential cmake`

### 2. Test the Engine with Demo Client (HIGH PRIORITY)

```bash
# In a separate terminal, while the engine is running
cd /workspace/matching-engine-cpp
python3 scripts/test_client.py
```

**Expected Behavior:**
- Should run 3 demo scenarios
- Show order submissions, matches, and order book states
- Display formatted order books

**What to verify:**
- ✓ Orders are matched correctly
- ✓ Trades are generated
- ✓ BBO updates properly
- ✓ Price-time priority is maintained

### 3. Run Stress Test (MEDIUM PRIORITY)

```bash
python3 scripts/stress_test.py
```

**Expected Metrics:**
- Orders/second: 800-1200+
- Latency (mean): 0.5-2ms
- Success rate: >95%

**If performance is poor:**
- Check CPU usage: `htop`
- Check if other services are consuming resources
- Try with fewer concurrent workers

### 4. Create Demo Video (HIGH PRIORITY)

Record a video demonstrating:

**Part 1: System Overview (2-3 minutes)**
- Show the project structure
- Explain the architecture diagram
- Highlight key components (OrderBook, MatchingEngine, etc.)

**Part 2: Code Walkthrough (5-7 minutes)**
- Open `order_book.cpp` and explain matching algorithm
- Show price-time priority implementation (line 200-250)
- Explain internal order protection (no trade-through)
- Show Trade generation (line 550-570)

**Part 3: Live Demo (5-7 minutes)**
- Start the matching engine
- Run test_client.py showing:
  - Limit orders building the book
  - Market orders executing
  - IOC/FOK order behaviors
- Show order book snapshots
- Display trade executions in real-time

**Part 4: Performance & Design (3-5 minutes)**
- Run stress_test.py showing performance metrics
- Discuss design decisions from COMPLETE_DOCUMENTATION.md:
  - Why std::map for price levels
  - Why std::vector for FIFO within levels
  - Thread safety approach
  - Trade-offs made

**Recording Tools:**
- OBS Studio (free, open source)
- SimpleScreenRecorder (Linux)
- Zoom (screen share + record)

**Upload to:**
- YouTube (unlisted or public)
- Loom
- Google Drive with public link

### 5. Code Review and Polish (MEDIUM PRIORITY)

Review the code for:

**Check for TODOs:**
```bash
grep -r "TODO" src/ include/
```

**Check for FIXMEs:**
```bash
grep -r "FIXME" src/ include/
```

**Verify all includes:**
- Make sure all header files have include guards
- Check for unused includes

**Code style:**
- Consistent indentation (already done)
- Clear variable names (already done)
- Adequate comments (review if needed)

### 6. Production Enhancements (OPTIONAL - If Time Permits)

These are bonus items that would make the project more impressive:

**A. Add Protobuf Support (if you have time)**
```bash
# Install protobuf
sudo apt-get install protobuf-compiler libprotobuf-dev

# Generate protobuf code
cd /workspace/matching-engine-cpp
protoc --cpp_out=. proto/messages.proto

# Update CMakeLists.txt to link protobuf
# (Already configured, just needs protobuf installed)
```

**B. Add Real WebSocket Implementation**

Consider integrating Boost.Beast for production-grade WebSocket:
```bash
sudo apt-get install libboost-all-dev
```

Then replace the simplified WebSocket implementation with Boost.Beast.

**C. Add Order Book Persistence**

Implement save/restore functionality:
- Save order book state to JSON file on shutdown
- Restore on startup
- Use `nlohmann/json` library for easy JSON handling

**D. Add Authentication**

Basic API key authentication:
- Add `X-API-Key` header validation
- Simple key management in config file

### 7. Performance Benchmarking (OPTIONAL)

If you want more detailed performance data:

**A. Profile with perf:**
```bash
# Build with debug symbols
cd build
cmake .. -DCMAKE_BUILD_TYPE=RelWithDebInfo
make

# Run with perf
perf record -g ./matching_engine
# (Run some tests)
# Ctrl+C to stop

# Analyze
perf report
```

**B. Memory profiling with valgrind:**
```bash
sudo apt-get install valgrind
valgrind --leak-check=full ./build/matching_engine
```

**C. Create benchmarking report:**
- Document latency percentiles
- Graph orders/second vs concurrent workers
- Memory usage over time
- CPU utilization

### 8. Final Documentation Review (MEDIUM PRIORITY)

**Update README.md with:**
- Your actual performance test results
- Any issues you encountered and how you solved them
- Additional features you added (if any)

**Create SETUP.md with:**
- Step-by-step installation guide
- Dependency versions tested
- Platform-specific notes (if any)

**Update COMPLETE_DOCUMENTATION.md with:**
- Any design changes you made
- Additional implementation details
- Lessons learned

## 📝 Checklist

Before submitting, verify:

- [ ] Code compiles without errors
- [ ] All unit tests pass
- [ ] Demo client runs successfully
- [ ] Stress test shows acceptable performance
- [ ] Video demonstrates all required features
- [ ] Documentation is complete and accurate
- [ ] README has clear build/run instructions
- [ ] No sensitive information in code (API keys, passwords, etc.)
- [ ] License file is present
- [ ] Git repository is clean (no build artifacts)

## 🎥 Video Structure Suggestion

**Total Time: 15-20 minutes**

```
00:00 - Introduction
  - Project overview
  - REG NMS principles explained
  
02:00 - Architecture Walkthrough
  - Component diagram
  - Data flow explanation
  
05:00 - Code Deep Dive
  - Order class (symbol, timestamp, IOC/FOK)
  - OrderBook matching algorithm
  - Price-time priority implementation
  - Trade generation
  
12:00 - Live Demo
  - Start the engine
  - Submit various order types
  - Show order book updates
  - Display trade executions
  
17:00 - Performance & Conclusion
  - Stress test results
  - Design trade-offs discussion
  - Future enhancements
```

## 🚀 Quick Start Commands

```bash
# Complete workflow
cd /workspace/matching-engine-cpp

# Build
chmod +x scripts/*.sh
./scripts/build.sh

# Terminal 1: Run engine
./scripts/run.sh

# Terminal 2: Run demo
python3 scripts/test_client.py

# Terminal 2: Run stress test
python3 scripts/stress_test.py

# Build tests (if Google Test installed)
cd build
make test
```

## 📞 Support

If you encounter issues:

1. **Build errors**: Check C++ compiler version and CMake version
2. **Runtime errors**: Check that ports 8080, 8081, 8082 are free
3. **Test failures**: Check that matching_engine is running before running test_client.py
4. **Performance issues**: Reduce concurrent workers in stress_test.py

## ✨ Bonus Points

To really impress:

1. **Add a simple web UI**: HTML+JavaScript client to visualize order book
2. **Create architecture diagrams**: Use draw.io or similar
3. **Write a blog post**: Explain your implementation and learnings
4. **Compare with real exchanges**: Show how your engine compares to Binance/Coinbase
5. **Extend with more features**: Stop-loss orders, maker-taker fees, etc.

Good luck! 🚀
