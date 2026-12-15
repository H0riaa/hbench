#include "hbench.h"
#include "json.hpp"
#include <fstream>

using json = nlohmann::ordered_json;

timer h;
void timer::start(const std::string &name)
{
    auto now = std::chrono::high_resolution_clock::now();
    std::lock_guard<std::mutex> lock(m);
    if (!traceStarted)
    {
        traceStart = now;
        traceStarted = true;
    }
    startTimes[{std::this_thread::get_id(), name}] = now;
}

void timer::stop(const std::string &name)
{
    auto end = std::chrono::high_resolution_clock::now();
    std::lock_guard<std::mutex> lock(m);
    auto id = std::this_thread::get_id();
    auto start = startTimes.at({id, name});
    if (threadIds.count(id) == 0)
    {
        int next = threadIds.size() + 1;
        threadIds[id] = next;
    }
    int tid = threadIds[id];
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    results[name].push_back(duration);
    auto timestamp =
        std::chrono::duration_cast<std::chrono::microseconds>(start - traceStart).count();
    traceResults[name].push_back({timestamp, duration, tid});
}

void timer::report()
{
    json j;
    j["traceEvents"] = json::array();
    for (auto &pair : traceResults)
    {
        const std::string &name = pair.first;
        for (const trace_event &event : pair.second)
        {
            json traceEvent;
            traceEvent["name"] = name;
            traceEvent["cat"] = "benchmark";
            traceEvent["ph"] = "X";
            traceEvent["ts"] = event.timestamp;
            traceEvent["dur"] = event.duration;
            traceEvent["pid"] = 1;
            traceEvent["tid"] = event.tid;
            j["traceEvents"].push_back(traceEvent);
        }
    }

    std::ofstream output_file("results.json");
    output_file << j.dump(4);
}
