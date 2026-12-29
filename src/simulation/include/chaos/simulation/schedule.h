// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/values/geometry.h"
#include "chaos/simulation/values/startup.h"

#include <chrono>

namespace chaos::simulation {

// Pure 60 Hz cadence policy. The schedule owns only the next due slot; the
// authoritative simulation frame and active elapsed time are supplied by the
// caller. Active elapsed time runs only while the simulation is Running.
class FrameSchedule
{
public:
    explicit FrameSchedule(FrameHandling handling);

    // Returns the number of frames due at activeElapsed and advances the next
    // slot when a due slot is observed. The run starts at base frame 0 and
    // authoritativeFrame is the simulation's current frame. An early wake
    // returns 0 and leaves the next deadline unchanged. On a due slot Drop
    // targets min(slot, finalFrame): an authoritative frame already ahead of
    // that target returns 0 while the due slot is still consumed (next slot
    // becomes slot + 1); Slowdown advances by 1 frame. Once authoritativeFrame
    // reaches finalFrame, no further frames are due and the next slot stays
    // unchanged.
    Frame due(Frame authoritativeFrame, std::chrono::nanoseconds activeElapsed);
    std::chrono::nanoseconds nextDeadline() const;

private:
    FrameHandling handling_;
    Frame nextSlot_ = 1;
};

} // namespace chaos::simulation
