#include "hbench.h"
#include "json.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <thread>

using json = nlohmann::ordered_json;

namespace hbench
{
timer &profiler()
{
    static timer instance;
    return instance;
}

void timer::start(const std::string &name)
{
    auto now = std::chrono::steady_clock::now();
    auto id = std::this_thread::get_id();
    std::lock_guard<std::mutex> lock(m);
    if (!trace_started)
    {
        trace_start = now;
        trace_started = true;
    }
    thread_number(id);
    start_times[{id, name}] = now;
}

void timer::stop(const std::string &name)
{
    auto end = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lock(m);
    auto id = std::this_thread::get_id();
    auto start = start_times.at({id, name});
    int tid = thread_ids.at(id);
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    auto timestamp =
        std::chrono::duration_cast<std::chrono::nanoseconds>(start - trace_start).count();
    if (trace_results.count(name) == 0)
    {
        trace_results[name] = std::vector<trace_event>();
        trace_results[name].reserve(1000);
    }
    trace_results[name].push_back({timestamp, duration, tid});
}

int timer::thread_number(std::thread::id id)
{
    if (thread_ids.count(id) == 0)
    {
        int next = static_cast<int>(thread_ids.size()) + 1;
        thread_ids[id] = next;
    }
    return thread_ids[id];
}

void timer::set_thread_name(const std::string &name)
{
    auto id = std::this_thread::get_id();
    std::lock_guard<std::mutex> lock(m);
    thread_names[thread_number(id)] = name;
}

void timer::report(const std::string &path)
{
    json j;
    j["traceEvents"] = json::array();
    for (auto &pair : trace_results)
    {
        const std::string &name = pair.first;
        for (const trace_event &event : pair.second)
        {
            json thread_event;
            thread_event["name"] = name;
            thread_event["cat"] = "benchmark";
            thread_event["ph"] = "X";
            thread_event["ts"] = static_cast<double>(event.timestamp_ns) / 1000.0;
            thread_event["dur"] = static_cast<double>(event.duration_ns) / 1000.0;
            thread_event["pid"] = 1;
            thread_event["tid"] = event.tid;
            j["traceEvents"].push_back(thread_event);
        }
    }

    for (auto &pair : thread_names)
    {
        json thread_name_event;
        thread_name_event["name"] = "thread_name";
        thread_name_event["ph"] = "M";
        thread_name_event["pid"] = 1;
        thread_name_event["tid"] = pair.first;
        thread_name_event["args"]["name"] = pair.second;
        j["traceEvents"].push_back(thread_name_event);
    }

    std::ofstream output_file(path);
    if (!output_file.is_open())
    {
        std::cerr << "hbench: could not open " << path << "\n";
        return;
    }
    output_file << j.dump();
}

void timer::print_stats(const std::string &name, int runs)
{
    if (runs <= 0)
    {
        return;
    }

    std::vector<double> durations;
    {
        std::lock_guard<std::mutex> lock(m);
        const auto &events = trace_results.at(name);
        for (size_t i = events.size() - size_t(runs); i < events.size(); i++)
        {
            durations.push_back(static_cast<double>(events[i].duration_ns) / 1000.0);
        }
    }

    std::sort(durations.begin(), durations.end());
    double sum = 0;
    for (double x : durations)
    {
        sum += x;
    }
    const double count = static_cast<double>(durations.size());
    double mean = sum / count;
    double var = 0;
    for (double x : durations)
    {
        var += (x - mean) * (x - mean);
    }
    double stddev = std::sqrt(var / static_cast<double>(durations.size()));

    std::cout << name << ": min " << durations.front() << " us, median "
              << durations[durations.size() / 2] << " us, mean " << mean << " us, max "
              << durations.back() << " us, stddev " << stddev << " us\n";
}
} // namespace hbench
