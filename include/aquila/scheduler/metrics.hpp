#pragma once

#include <atomic>
#include <cstdint>

namespace aquila::scheduler {

struct WorkerStats {
    std::atomic<std::uint64_t> local_executions{0};
    std::atomic<std::uint64_t> successful_steals{0};
    std::atomic<std::uint64_t> failed_steals{0};
    std::atomic<std::uint64_t> idle_cycles{0};
};

struct SchedulerStats {
    std::uint64_t total_executed = 0;
    std::uint64_t total_steals = 0;
    double steal_ratio = 0.0;
    double idle_ratio = 0.0;
};

} // namespace aquila::scheduler
