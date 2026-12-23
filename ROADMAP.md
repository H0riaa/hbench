# Roadmap

Next steps for hbench, in the order I'd do them. Each item is meant to be one small commit.

## 1. Remove

- [x] **`HSTART` / `HSTOP`**: they hide a `for` loop that runs the block 1000 times, they break if the names don't match, and they can't be nested safely. `scoped` covers the same need with no hidden loop.
- [x] **Default name `"manual"`** on `start()` / `stop()` / `scope_timer`: an unnamed zone is useless in the trace. Make the name required.
- [x] **`results` map**: filled in `stop()` and never read. Either remove it or use it for console statistics (see 3).
- [x] **Unused includes** in `hbench.h`: `<algorithm>`, `<iostream>`.
- [x] **`.vscode/settings.json`** is tracked even though `.vscode/` is in `.gitignore`: `git rm --cached -r .vscode`.

## 2. Change

- [x] **Rename `scope_timer` to `scoped`**, inside a `hbench` namespace: `hbench::scoped z("load");`.
  A bare `scoped` in the global namespace is too generic and will collide with user code.
- [x] **Move everything into `namespace hbench`**, including the global `h` (e.g. `hbench::profiler()`). Right now `h`, `timer` and `trace_event` are global names.da
- [x] **Add `#pragma once`** to `hbench.h`.
- [x] **`steady_clock` + nanoseconds** in stead of `high_resolution_clock` + microseconds.
  `steady_clock` never goes backwards. Anything under 1 µs currently shows as `0`. Write `ts` / `dur` as `ns / 1000.0`.
- [x] **Assign the thread number in `start()`**, not in `stop()`. The id should exist as soon as the thread records anything.
- [x] **`report(path)`**: let the user choose the output file. Use `dump()` without indentation, because the file gets large fast.
- [x] **Split the build**: `add_library(hbench src/timer.cpp)` + `examples/example.cpp` linked against it.
- [x] **Fix the README**: it says C++23 and CMake 4.4.2, but the project uses C++17 and CMake 3.20+.

## 3. Add

- [ ] **Memory profiling** (see below).
- [x] **Console statistics** after a benchmark: min, median, average, max, standard deviation.
- [x] **`hbench::do_not_optimize(x)`**: with `-O2` the compiler deletes loops whose result is unused (e.g. `test2`), and you end up measuring nothing.
- [x] **Configurable iterations / warmup** for `HBENCH` instead of the hard-coded 100 / 1000.
- [ ] **Thread names**: `hbench::set_thread_name("worker 1")`, written as `"ph": "M"` metadata events so Perfetto shows names instead of numbers.
- [ ] **Compile-time off switch**: when `HBENCH_ENABLE` is not defined, every macro and `scoped` compiles to nothing, so instrumentation can stay in release code at zero cost.
- [ ] **Tests + CI**: a few tests for start/stop, nesting, threads and JSON output; a GitHub Actions workflow building on Linux (GCC, Clang) and Windows (MSVC).
- [ ] **LICENSE** (e.g. MIT). Without one, nobody is legally allowed to use the code.

## Memory profiling

**Yes, it's possible.** The portable way is to **replace the global `operator new` / `operator delete`**. This is the approach Tracy documents for its `TracyAlloc` / `TracyFree`.

### Design

- **Opt-in.** Replacing `operator new` affects the whole program, so a library must never do it by default.
  A CMake option `HBENCH_MEMORY=ON` compiles an extra file, `src/memory.cpp`, with the overrides. Off means no overrides.
- **Runtime on/off switch.** `hbench::track_memory(true / false)`. It's a cheap `std::atomic<bool>` check inside `new`.
- **Per-thread counters** (`thread_local`, so no mutex inside `new`):
  number of allocations, bytes allocated, bytes freed.
- **Integrated into `scoped`.** The constructor snapshots the thread's counters and the destructor takes the difference.
  The event then gets `"args": { "allocs": 12, "bytes": 4096 }`, which Perfetto shows when you click the zone.
- **Optional heap counter track.** Write `"ph": "C"` counter events with the current heap size, so Perfetto draws a memory graph over time.

### Pitfalls

- **Recursion.** hbench itself allocates (`std::string`, `std::map`, `std::vector`), and that calls our `operator new` again.
  Guard it with a `thread_local bool insideHbench` and skip counting while it's set.
- **Size on `delete`.** Plain `operator delete(void*)` doesn't receive the size. Either store the size in a small header before the block,
  or ask the allocator (`malloc_usable_size` on Linux, `_msize` on Windows).
- **All the overloads.** You must replace at least `new(size_t)`, `delete(void*)` and `delete(void*, size_t)`.
  For over-aligned types, also replace the `std::align_val_t` versions, and keep aligned and unaligned pairs separate.
- **Coverage.** `operator new` only sees C++ allocations, so plain `malloc` / `free` (C libraries, `strdup`, ...) is invisible.
  For those:
  - Linux, static: link with `-Wl,--wrap=malloc,--wrap=free` and implement `__wrap_malloc`, which calls `__real_malloc`.
  - Linux, any binary: an `LD_PRELOAD` library. This is what heaptrack does.
  - Windows: no clean equivalent. It needs API hooking (e.g. Detours), so it's out of scope.

**Recommendation:** start with `operator new` / `delete` only. It's portable, covers almost all C++ code, and plugs straight into `scoped`.

### Target API

```cpp
hbench::track_memory(true);

{
    hbench::scoped z("load");   // time + allocations of this scope
    load();
}

hbench::report("results.json");
```
