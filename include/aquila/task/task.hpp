#pragma once
#include <functional>
#include <atomic>
#include "aquila/core/types.hpp"
#include "aquila/task/task_priority.hpp"

namespace aquila::task {

class Task {
public:
    using TaskFn = std::function<void()>;

    Task(TaskFn fn, TaskPriority priority);

    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

    Task(Task&& other) noexcept;
    Task& operator=(Task&&) noexcept;

    void execute();
    void cancel();
    bool is_cancelled() const noexcept;

    TaskPriority priority() const noexcept;
    core::TaskId id() const noexcept;

private:
    core::TaskId id_;
    TaskFn fn_;
    TaskPriority priority_;
    std::atomic<bool> cancelled_;
};

}
