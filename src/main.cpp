#include <iostream>
#include "aquila/scheduler/scheduler.hpp"

int main() {
    aquila::scheduler::SchedulerConfig config;
    config.worker_count = 4;

    aquila::scheduler::Scheduler scheduler(config);

    for (int i = 0; i < 50; ++i) {
        scheduler.submit(
            aquila::task::Task(
                [i]() {
                    volatile std::uint64_t x = 0;
                    for (std::uint64_t j = 0; j < 10'000'000; ++j)
                        x += j;
                    std::cout << "Task " << i << " done\n";
                },
                i % 3 == 0
                    ? aquila::task::TaskPriority::High
                    : aquila::task::TaskPriority::Normal
            )
        );
    }

    scheduler.shutdown();
    scheduler.wait();

    std::cout << "All tasks completed.\n";
}
