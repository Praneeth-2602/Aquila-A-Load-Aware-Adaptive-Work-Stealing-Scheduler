#pragma once

#include <vector>
#include <thread>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <memory>

#include "aquila/task/task.hpp"
#include "aquila/scheduler/scheduler_config.hpp"

namespace aquila::scheduler
{

    class Scheduler
    {
    public:
        explicit Scheduler(const SchedulerConfig &config);
        ~Scheduler();

        // Print collected metrics to stdout (debug/CLI helper)
        void print_metrics() const;

        void submit(task::Task task);
        void shutdown();
        void wait();

    private:
        struct WorkerQueue
        {
            std::deque<task::Task> high;
            std::deque<task::Task> normal;
            std::deque<task::Task> low;
            std::mutex mutex;
        };

        struct WorkerStats
        {
            std::atomic<uint64_t> local_exec{0};
            std::atomic<uint64_t> steals{0};
            std::atomic<uint64_t> failed_steals{0};
            std::atomic<uint64_t> idle_cycles{0};
        };

        void worker_loop(core::WorkerId id);
        bool try_pop_local(core::WorkerId id, task::Task &out);
        bool try_steal(core::WorkerId thief, task::Task &out);

        std::vector<std::unique_ptr<WorkerStats>> stats_;
        std::vector<std::thread> workers_;
        std::vector<std::unique_ptr<WorkerQueue>> queues_;

        std::atomic<bool> shutdown_requested_{false};
        std::condition_variable cv_;
        std::mutex cv_mutex_;

        std::atomic<std::uint64_t> tasks_executed_{0};

        SchedulerConfig config_;
    };

}
