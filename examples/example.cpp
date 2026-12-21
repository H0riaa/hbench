#include "hbench.h"
#include <cstdlib>
#include <thread>
#include <vector>

void test()
{
    volatile int x = 0;

    for (int i = 0; i < 100000; i++)
    {
        x += rand();
        hbench::do_not_optimize(x);
    }
}

void test2(int a)
{
    volatile int x = 0;
    for (int i = 0; i < a; i++)
    {
        x++;
        hbench::do_not_optimize(x);
    }
}

void test3(int a, int b)
{
    volatile int s = 0;
    for (int i = 0; i < b; i++)
    {
        s += a;
        hbench::do_not_optimize(s);
    }
}

int main()
{
    HBENCH(test);

    HBENCH([]() { test2(100000); });

    HBENCH([]() { test3(5, 10000); });
    {
        hbench::scoped t("scope");
        int q = 0;
        for (int i = 0; i < 1000; i++)
        {
            for (int i = 0; i < 100000; i++)
            {
                q += rand();
            }
            (void)q;
        }
    }

    std::vector<std::thread> workers;
    workers.reserve(4);
    for (int t = 0; t < 4; t++)
    {
        workers.emplace_back(
            [&]()
            {
                for (int i = 0; i < 100; i++)
                {
                    hbench::scoped s("thread test");
                    test2(100000);
                }
            });
    }
    for (auto &w : workers)
    {
        w.join();
    }

    hbench::profiler().report("results.json");

    return 0;
}
