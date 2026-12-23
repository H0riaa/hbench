# hbench

A small C++17 instrumentation profiler and microbenchmark library that exports Chrome Trace Event JSON for [Perfetto](https://ui.perfetto.dev/).

```cpp
#include "hbench.h"
#include <thread>

void load_level() { /* ... */ }
void sort_numbers(int n) { /* ... */ }

int main()
{
    HBENCH(load_level);                        // 100 warmup + 1000 recorded runs
    HBENCH([] { sort_numbers(10000); });       // functions with arguments: wrap in a lambda

    {
        hbench::scoped zone("startup");        // RAII zone, name required, closed at }
        load_level();
    }

    std::thread worker([] {
        hbench::scoped zone("worker");         // zones work from any thread
        sort_numbers(10000);
    });
    worker.join();

    hbench::profiler().report("results.json");     // once, after all threads are done
}
```

Open `results.json` in [ui.perfetto.dev](https://ui.perfetto.dev/): every run is a separate slice, one track per thread.

## Features

- `HBENCH(fn)`: warmup, then one trace event per iteration, so the full distribution is visible, not just a mean.
- `hbench::scoped`: RAII zones, usable from any thread, nestable as long as nested zones have different names.
- `std::chrono::steady_clock`, nanosecond resolution (written as fractional µs).
- Output in Chrome Trace Event format (`"ph": "X"` complete events), readable by Perfetto and `chrome://tracing`.

## Integration

Add `include/` to your include path and compile `src/timer.cpp` with your project. Link a threads library on Linux (`Threads::Threads` in CMake). Call `report` once, at shutdown.

## Limitations

- Warmup and iteration counts are fixed at 100 / 1000.
- Every zone takes a global mutex on `start` and `stop`, which adds overhead and serializes threads.
- Events are kept in memory until `report` is called.

## Building the example

C++17, CMake 3.20+. GCC and Clang on Linux, MSVC on Windows.

```
cmake -S . -B build
cmake --build build
cd build && ./example
```

[nlohmann/json](https://github.com/nlohmann/json) is bundled in `include/json.hpp`. See [ROADMAP.md](ROADMAP.md) for planned work.
