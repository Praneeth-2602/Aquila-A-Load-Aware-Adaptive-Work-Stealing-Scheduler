#pragma once
#include <cstdint>

namespace aquila::task {

enum class TaskPriority : std::uint8_t {
    High = 0,
    Normal = 1,
    Low = 2
};

}
