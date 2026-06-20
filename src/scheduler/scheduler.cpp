#include "aquila/scheduler/scheduler.hpp"
#include <optional>
#include <stdexcept>
#include <iostream>

namespace aquila::scheduler
{

    Scheduler::Scheduler(const SchedulerConfig &config)
        : config_(config)
    {
        std::size_t count = config_.worker_count;
        if (count == 0)
        {
            count = std::thread::hardware_concurrency();
            if (count == 0)
                count = 2;
        }

        queues_.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            queues_.push_back(std::make_unique<WorkerQueue>());
        }

        // per-worker metrics
        stats_.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            stats_.push_back(std::make_unique<WorkerStats>());
        }

        workers_.reserve(count);

        for (std::size_t i = 0; i < count; ++i)
        {
            workers_.emplace_back([this, i]()
                                  { worker_loop(static_cast<core::WorkerId>(i)); });
        }
    }

    Scheduler::~Scheduler()
    {
        shutdown();
        wait();

        // print collected worker metrics after all workers have stopped
        print_metrics();
    }

    void Scheduler::submit(task::Task task)
    {
        if (shutdown_requested_.load())
            throw std::runtime_error("Submit after shutdown");

        // Route all tasks to worker 0 only (for debugging / deterministic assignment)
        std::size_t idx = 0;
        auto &q = *queues_[idx];

        {
            std::lock_guard<std::mutex> lock(q.mutex);
            switch (task.priority())
            {
            case task::TaskPriority::High:
                q.high.push_back(std::move(task));
                break;
            case task::TaskPriority::Normal:
                q.normal.push_back(std::move(task));
                break;
            case task::TaskPriority::Low:
                q.low.push_back(std::move(task));
                break;
            }
        }

        cv_.notify_one();
    }

    void Scheduler::shutdown()
    {
        shutdown_requested_.store(true);
        cv_.notify_all();
    }

    void Scheduler::wait()
    {
        for (auto &t : workers_)
        {
            if (t.joinable())
                t.join();
        }
    }

    bool Scheduler::try_pop_local(core::WorkerId id, task::Task &out)
    {
        auto &q = *queues_[id];
        std::lock_guard<std::mutex> lock(q.mutex);

        if (!q.high.empty())
        {
            out = std::move(q.high.front());
            q.high.pop_front();
            return true;
        }
        if (!q.normal.empty())
        {
            out = std::move(q.normal.front());
            q.normal.pop_front();
            return true;
        }
        if (!q.low.empty())
        {
            out = std::move(q.low.front());
            q.low.pop_front();
            return true;
        }
        return false;
    }

    bool Scheduler::try_steal(core::WorkerId thief, task::Task &out)
    {
        for (std::size_t i = 0; i < queues_.size(); ++i)
        {
            if (i == thief)
                continue;

            auto &q = *queues_[i];
            std::lock_guard<std::mutex> lock(q.mutex);

            if (!q.low.empty())
            {
                out = std::move(q.low.back());
                q.low.pop_back();
                return true;
            }
            if (!q.normal.empty())
            {
                out = std::move(q.normal.back());
                q.normal.pop_back();
                return true;
            }
        }
        return false;
    }

    void Scheduler::worker_loop(core::WorkerId id)
    {
        std::size_t consecutive_failures = 0;
        while (true)
        {
            task::Task task([] {}, task::TaskPriority::Normal);
            bool local = false;
            bool stolen = false;

            local = try_pop_local(id, task);
            if (!local)
            {
                stolen = try_steal(id, task);
            }

            if (!local && !stolen)
            {
                // failed to find work; record a failed steal attempt and idle
                stats_[id]->failed_steals.fetch_add(1, std::memory_order_relaxed);
                stats_[id]->idle_cycles.fetch_add(1, std::memory_order_relaxed);

                std::unique_lock<std::mutex> lock(cv_mutex_);
                cv_.wait(lock, [&]
                         { return shutdown_requested_.load(); });

                if (shutdown_requested_.load())
                {
                    bool empty = true;
                    for (auto &qp : queues_)
                    {
                        auto &q = *qp;
                        std::lock_guard<std::mutex> qlock(q.mutex);
                        empty &= q.high.empty() && q.normal.empty() && q.low.empty();
                    }
                    if (empty)
                        return;
                }

                continue;
            }

            // record which kind of acquisition succeeded
            if (local)
            {
                stats_[id]->local_exec.fetch_add(1, std::memory_order_relaxed);
            }
            else if (stolen)
            {
                stats_[id]->steals.fetch_add(1, std::memory_order_relaxed);
            }

            if (!task.is_cancelled())
            {
                task.execute();
                tasks_executed_.fetch_add(1);
            }
        }
    }

}

void aquila::scheduler::Scheduler::print_metrics() const
{
    std::uint64_t total_local = 0;
    std::uint64_t total_steals = 0;
    std::uint64_t total_failed = 0;
    std::uint64_t total_idle = 0;

    for (std::size_t i = 0; i < stats_.size(); ++i)
    {
        total_local += stats_[i]->local_exec.load();
        total_steals += stats_[i]->steals.load();
        total_failed += stats_[i]->failed_steals.load();
        total_idle += stats_[i]->idle_cycles.load();
    }

    auto total_executed = tasks_executed_.load();

    std::cout << "Workers: " << stats_.size() << "\n";
    std::cout << "Total executed: " << total_executed << "\n";

    for (std::size_t i = 0; i < stats_.size(); ++i)
    {
        std::cout << "Worker " << i << ": local=" << stats_[i]->local_exec.load()
                  << ", steals=" << stats_[i]->steals.load()
                  << ", failed=" << stats_[i]->failed_steals.load()
                  << ", idle=" << stats_[i]->idle_cycles.load() << "\n";
    }

    double steal_ratio = 0.0;
    if ((total_local + total_steals) > 0)
    {
        steal_ratio = double(total_steals) / double(total_local + total_steals);
    }

    std::cout << "Steal ratio: " << (steal_ratio * 100.0) << "%\n";
    std::cout << "Idle cycles (total): " << total_idle << "\n";
}
