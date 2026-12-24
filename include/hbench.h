#pragma once
#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#if defined(_msc_ver)
#include <intrin.h>
#endif

#define HBENCH(func) hbench::profiler().time(func, #func)
#define HBENCH_N(func, warmup, runs) hbench::profiler().time(func, #func, warmup, runs)

namespace hbench
{

struct trace_event
{
    long long timestamp_ns;
    long long duration_ns;
    int tid;
};

template <typename T> inline void do_not_optimize(const T &value)
{
#if defined(_MSC_VER)
    (void)*reinterpret_cast<const volatile char *>(&value);
    _readWriteBarrier();
#else
    asm volatile("" : : "r,m"(value) : "memory");
#endif
}

class timer
{
  private:
    std::map<std::pair<std::thread::id, std::string>, std::chrono::steady_clock::time_point>
        start_times;
    std::map<std::thread::id, int> thread_ids;
    std::mutex m;
    std::map<std::string, std::vector<trace_event>> trace_results;
    std::chrono::steady_clock::time_point trace_start;
    std::map<int, std::string> thread_names;
    int thread_number(std::thread::id id);

    void print_stats(const std::string &name, int runs);

    bool trace_started = false;

  public:
    void start(const std::string &name);
    void stop(const std::string &name);
    void set_thread_name(const std::string &name);
    template <typename Func>
    void time(Func func, const std::string &name, int warmup = 100, int runs = 1000)
    {
        for (int i = 0; i < warmup; i++)
        {
            func();
        }
        for (int i = 0; i < runs; i++)
        {
            start(name);
            func();
            stop(name);
        }
        print_stats(name, runs);
    }

    void report(const std::string &path);
};
timer &profiler();
inline void set_thread_name(const std::string &name) { profiler().set_thread_name(name); }

class scoped
{
  private:
    std::string name;

  public:
    explicit scoped(const std::string &timer_name)
    {
        name = timer_name;
        profiler().start(name);
    }
    ~scoped() { profiler().stop(name); }
};
} // namespace hbench