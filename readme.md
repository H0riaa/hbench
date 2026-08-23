# hbench

**hbench** is a lightweight C++ profiling and benchmarking library designed to measure code execution time. It provides a simple API for function benchmarking, manual profiling, and RAII-based scoped timers.

It uses `std::chrono` high-resolution clocks for accurate measurements and exports benchmark results as a Perfetto-compatible JSON trace.

## Features

- Function benchmarking (`HBENCH()`)
- Manual profiling (`HSTART()` / `HSTOP()`)
- RAII scoped timer
- High-resolution timing using `std::chrono`
- Perfetto-compatible JSON trace export
- Individual timing events for each benchmark execution
- Measurements stored in microseconds (`us`)

## Requirements

- C++23
- CMake 4.4.2

## Cross-platform Support

- Windows (MSVC)
- Linux (GCC/g++)

## Tools

- CMake
- clang-format
- nlohmann/json

## Visualization

- Perfetto

## Usage

Include the library header:

```cpp
#include "hbench.h"
```

Then use one of the available profiling methods:

## Function benchmarking
* For functions without parameters, directly use `HBENCH()`:

```cpp
HBENCH(test);
```

* For functions that require parameters, use a **lambda**:
```HBENCH([&]() { test2(g); });```

`HBENCH()` performs a warmup phase followed by 1000 timed executions

## Manual profiling
```cpp
HSTART("test");

    // code to profile

HSTOP("test");
```

`HSTART()` and `HSTOP()` measure the execution time of the code between them
## RAII scoped timer
```cpp
{
    scope_timer timer("scope");

    // code to profile
}
```
The timer automatically starts when the object is created and stops when it goes out of scope.
## Output
After running the benchmarks, hbench automatically generates a `results.json` file containing a **Perfetto-compatible** trace.

Each benchmark execution is stored as an individual trace event containing:

* Event name
* Timestamp
* Duration
* Process ID
* Thread ID

All timing measurements are stored in microseconds (`us`).


## Example
```cpp
{
    "traceEvents": [
        {
            "name": "test2",
            "cat": "benchmark",
            "ph": "X",
            "ts": 292293,
            "dur": 264,
            "pid": 1,
            "tid": 1
        },
        {
            "name": "test2",
            "cat": "benchmark",
            "ph": "X",
            "ts": 292560,
            "dur": 298,
            "pid": 1,
            "tid": 1
        }
    ]
}
```

Each `traceEvent` represents one execution of the benchmark.

The trace contains 1000 individual timing events.

## Perfetto

The generated `results.json` file can be opened using the [Perfetto UI](https://ui.perfetto.dev/)

Open the Perfetto UI and load `results.json` using **Open Trace** or by **dragging and dropping** the file into the interface

## Building

hbench uses **CMake** for building.

1. Create a build directory:
```
mkdir build
cd build
```

2. Configure the project:
```
cmake ..
```

3. Build the library:
```
cmake --build .
```
## Run

### Windows
```
.\Debug\hbench.exe
```
### Linux
```
./hbench
```