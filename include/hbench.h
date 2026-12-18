#pragma once
#include "hbench.h"
#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#define HBENCH(func) hbench::profiler().time(func, #func)

namespace hbench
{

struct trace_event
{
    long long timestamp;
    long long duration;
    int tid;
};

class timer
{
  private:
    std::map<std::pair<std::thread::id, std::string>,
             std::chrono::high_resolution_clock::time_point>
        start_times;
    std::map<std::thread::id, int> thread_ids;
    std::mutex m;
    std::map<std::string, std::vector<trace_event>> trace_results;
    std::chrono::high_resolution_clock::time_point trace_start;

    bool trace_started = false;

  public:
    void start(const std::string &name);
    void stop(const std::string &name);
    template <typename Func> void time(Func func, const std::string &name)
    {
        const int warmup = 100;
        for (int i = 0; i < warmup; i++)
        {
            func();
        }
        for (int i = 0; i < 1000; i++)
        {
            start(name);
            func();
            stop(name);
        }
    }
    void report(const std::string &path);
};
timer &profiler();
class scope_timer
{
  private:
    std::string name;

  public:
    explicit scope_timer(const std::string &timer_name)
    {
        name = timer_name;
        profiler().start(name);
    }
    ~scope_timer() { profiler().stop(name); }
};
} // namespace hbench