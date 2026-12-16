#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#define HBENCH(func) h.time(func, #func)
#define HSTART(name)                                                                               \
    for (int i = 0; i < 1000; i++)                                                                 \
    {                                                                                              \
        h.start(name);
#define HSTOP(name)                                                                                \
    h.stop(name);                                                                                  \
    }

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
    std::map<std::string, std::vector<long long>> results;
    std::map<std::thread::id, int> thread_ids;
    std::mutex m;
    std::map<std::string, std::vector<trace_event>> trace_results;
    std::chrono::high_resolution_clock::time_point trace_start;

    bool trace_started = false;

  public:
    void start(const std::string &name = "manual");
    void stop(const std::string &name = "manual");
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
    void report();
};
extern timer h;
class scope_timer
{
  private:
    std::string name;

  public:
    scope_timer(const std::string &timer_name = "manual")
    {
        name = timer_name;
        h.start(name);
    }
    ~scope_timer() { h.stop(name); }
};