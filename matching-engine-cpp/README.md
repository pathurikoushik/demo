# High-Performance Cryptocurrency Matching Engine

This project implements a high-performance cryptocurrency matching engine designed to handle order processing efficiently. The engine supports various order types and prioritizes matching based on price-time priority.

## Project Structure

- **src/**: Contains the source code for the matching engine.
  - **main.cpp**: Entry point of the application.
  - **engine/**: Implements core functionalities such as order management and matching logic.
  - **network/**: Manages incoming connections and communication.
  - **utils/**: Provides utility functions like logging and metrics collection.

- **include/**: Contains header files for the classes used in the engine.

- **tests/**: Contains unit and integration tests to ensure the correctness of the engine.

- **benchmarks/**: Contains benchmarking code to evaluate performance metrics.

- **proto/**: Contains protocol buffer definitions for API messages.

- **tools/**: Contains scripts for generating protocol buffer code and performance tracing.

- **scripts/**: Contains scripts for running tests and benchmarks.

- **cmake/**: Contains CMake modules for dependency management.

- **docs/**: Contains documentation related to architecture and API specifications.

## Setup Instructions

1. **Clone the repository**:
   ```
   git clone <repository-url>
   cd matching-engine-cpp
   ```

2. **Install dependencies**:
   Ensure you have CMake and a C++ compiler installed. You may also need to install additional libraries as specified in `CMakeLists.txt`.

3. **Build the project**:
   ```
   mkdir build
   cd build
   cmake ..
   make
   ```

4. **Run the application**:
   After building, you can run the matching engine executable located in the `build` directory.

## Usage

The matching engine can be interacted with via a network API. Refer to `docs/api.md` for detailed API specifications and usage examples.

## Testing

To run the tests, execute the following script:
```
scripts/run_tests.sh
```

## Benchmarking

To run the benchmarks, use the following command:
```
scripts/run_benchmarks.sh
```

## License

This project is licensed under the MIT License. See the LICENSE file for more details.