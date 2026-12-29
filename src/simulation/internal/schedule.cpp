// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/schedule.h"

#include <algorithm>
#include <cstdint>

namespace chaos::simulation {
namespace {

constexpr std::int64_t nanosecondsPerSecond = 1'000'000'000;
constexpr std::int64_t slotsPerSecond = framesPerSecond;

// floor(60 * activeElapsed / 1e9) without overflowing activeElapsed * 60.
Frame slotFor(std::chrono::nanoseconds activeElapsed)
{
    const auto elapsed = activeElapsed.count();
    if (elapsed <= 0)
        return 0;
    const std::int64_t seconds = elapsed / nanosecondsPerSecond;
    const std::int64_t remainder = elapsed % nanosecondsPerSecond;
    return static_cast<Frame>(seconds * slotsPerSecond +
                              (remainder * slotsPerSecond) / nanosecondsPerSecond);
}

// ceil(slot * 1e9 / 60) without overflowing slot * 1e9; deadlines beyond the
// representable nanosecond range saturate at duration::max().
std::chrono::nanoseconds deadlineFor(Frame slot)
{
    if (slot <= 0)
        return std::chrono::nanoseconds::zero();
    const std::int64_t quotient = slot / slotsPerSecond;
    const std::int64_t remainder = slot % slotsPerSecond;
    const std::int64_t maxNanoseconds =
        static_cast<std::int64_t>(std::chrono::nanoseconds::max().count());
    if (quotient > maxNanoseconds / nanosecondsPerSecond)
        return std::chrono::nanoseconds::max();
    const std::int64_t base = quotient * nanosecondsPerSecond;
    const std::int64_t tail =
        (remainder * nanosecondsPerSecond + slotsPerSecond - 1) / slotsPerSecond;
    if (base > maxNanoseconds - tail)
        return std::chrono::nanoseconds::max();
    return std::chrono::nanoseconds{base + tail};
}

} // namespace

FrameSchedule::FrameSchedule(FrameHandling handling) : handling_(handling) {}

Frame FrameSchedule::due(Frame authoritativeFrame, std::chrono::nanoseconds activeElapsed)
{
    if (authoritativeFrame >= finalFrame)
        return 0;

    const Frame slot = slotFor(activeElapsed);
    if (slot < nextSlot_)
        return 0;

    // Consume the due slot even when Drop finds the authoritative frame ahead
    // of the target; nextSlot_ becomes slot + 1 in both modes.
    nextSlot_ = slot + 1;
    if (handling_ == FrameHandling::Drop) {
        // Runs start at base frame 0, so Drop targets min(slot, 600).
        const Frame target = std::min<Frame>(slot, finalFrame);
        const Frame current = std::max<Frame>(authoritativeFrame, 0);
        return target > current ? target - current : 0;
    }
    return 1;
}

std::chrono::nanoseconds FrameSchedule::nextDeadline() const
{
    return deadlineFor(nextSlot_);
}

} // namespace chaos::simulation
