#include "aquila/task/task.hpp"
#include <atomic>

namespace aquila::task
{

    static std::atomic<core::TaskId> global_id{0};

    Task::Task(TaskFn fn, TaskPriority priority)
        : id_(++global_id),
          fn_(std::move(fn)),
          priority_(priority),
          cancelled_(false)
    {
    }

    Task::Task(Task&& other) noexcept
        : id_(other.id_),
          fn_(std::move(other.fn_)),
          priority_(other.priority_),
          cancelled_(other.cancelled_.load(std::memory_order_relaxed))
    {
    }

    Task& Task::operator=(Task&& other) noexcept {
        if (this != &other) {
            id_ = other.id_;
            fn_ = std::move(other.fn_);
            priority_ = other.priority_;
            cancelled_.store(other.cancelled_.load(std::memory_order_relaxed),
                             std::memory_order_relaxed);
        }
        return *this;
    }

    void Task::execute()
    {
        if (!cancelled_.load(std::memory_order_acquire))
            fn_();
    }

    void Task::cancel()
    {
        cancelled_.store(true, std::memory_order_release);
    }

    bool Task::is_cancelled() const noexcept
    {
        return cancelled_.load(std::memory_order_acquire);
    }

    TaskPriority Task::priority() const noexcept
    {
        return priority_;
    }

    core::TaskId Task::id() const noexcept
    {
        return id_;
    }
}
