// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include <cstdint>

namespace chaos::simulation {

using Frame = std::int64_t;

struct Snapshot
{
    Frame frame = 0;
};

} // namespace chaos::simulation
