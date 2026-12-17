#include "test_util.h"
#include "ThreadPool.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

void ExecutesEveryTask() {
    std::atomic<int> completed{0};
    ThreadPool pool(4);
    for (int i = 0; i < 1000; ++i)
        pool.AddTask([&] { completed.fetch_add(1); });
    pool.WaitUntilDone();
    CHECK(completed == 1000);
}
void WaitsForRunningTasks() {
    std::atomic<int> completed{0};
    ThreadPool pool(3);
    for (int i = 0; i < 12; ++i) {
        pool.AddTask([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            ++completed;
        });
    }
    pool.WaitUntilDone();
    CHECK(completed == 12);
}
void CanReusePool() {
    std::atomic<int> completed{0};
    ThreadPool pool(2);
    pool.AddTask([&] { ++completed; });
    pool.WaitUntilDone();
    pool.AddTask([&] { ++completed; });
    pool.WaitUntilDone();
    CHECK(completed == 2);
}
void DestructorWaitsForTasks() {
    std::atomic<int> completed{0};
    {
        ThreadPool pool(2);
        for (int i = 0; i < 20; ++i)
            pool.AddTask([&] { ++completed; });
    }
    CHECK(completed == 20);
}
int main() {
    try {
        RUN(ExecutesEveryTask); RUN(WaitsForRunningTasks);
        RUN(CanReusePool); RUN(DestructorWaitsForTasks);
        std::cout << "All ThreadPool tests passed\n"; return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; return 1;
    }
}
