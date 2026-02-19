#pragma once
#include <cstddef>

namespace aquila::scheduler {

struct SchedulerConfig {
    std::size_t worker_count = 0;
};

}
