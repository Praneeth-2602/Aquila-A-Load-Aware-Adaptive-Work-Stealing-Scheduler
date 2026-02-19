#pragma once
#include <cstdint>
#include <chrono>

namespace aquila::core {

using TaskId = std::uint64_t;
using WorkerId = std::uint32_t;

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

}
