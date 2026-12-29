// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/schedule.h"
#include "chaos/simulation/simulation.h"
#include "fixtures.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <utility>

namespace {

using namespace std::chrono_literals;
using chaos::simulation::Command;
using chaos::simulation::Frame;
using chaos::simulation::FrameHandling;
using chaos::simulation::FrameSchedule;
using chaos::simulation::Outcome;
using chaos::simulation::RunPhase;
using chaos::simulation::Simulation;
using chaos::simulation::SimulationConfig;
using chaos::simulation::SourcePhase;

namespace fixtures = chaos::simulation::fixtures;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "schedule-test.cpp:" << line << ": check failed: " << expression << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)

std::int64_t oracleDeadline(std::int64_t slot)
{
    // Exact direct formula for slots up to 751: slot * 1e9 fits int64.
    return (slot * 1'000'000'000LL + 59) / 60;
}

FrameHandling handlingFor(bool drop)
{
    return drop ? FrameHandling::Drop : FrameHandling::Slowdown;
}

bool sameNanoseconds(std::chrono::nanoseconds actual, std::int64_t expected)
{
    return actual == std::chrono::nanoseconds{expected};
}

bool sameNanoseconds(std::chrono::nanoseconds actual, std::chrono::nanoseconds expected)
{
    return actual == expected;
}

void checkGoldenFixtures()
{
    for (const auto &deadline : chaos::simulation::fixtures::scheduleDeadlines) {
        if (deadline.slot == 1) {
            for (bool drop : {true, false}) {
                FrameSchedule schedule(handlingFor(drop));
                EXPECT(sameNanoseconds(schedule.nextDeadline(), deadline.deadlineNanoseconds));
            }
        }
        // Reach nextSlot == slot by observing the preceding due slot once.
        if (deadline.slot > 1) {
            for (bool drop : {true, false}) {
                FrameSchedule schedule(handlingFor(drop));
                const std::int64_t previousDeadline = oracleDeadline(deadline.slot - 1);
                EXPECT(sameNanoseconds(schedule.nextDeadline(), oracleDeadline(1)));
                const Frame due = schedule.due(0, std::chrono::nanoseconds{previousDeadline});
                EXPECT(due > 0);
                EXPECT(sameNanoseconds(schedule.nextDeadline(), deadline.deadlineNanoseconds));
            }
        }
    }

    for (const auto &c : chaos::simulation::fixtures::scheduleCases) {
        FrameSchedule schedule(handlingFor(c.drop));
        const Frame due = schedule.due(
            c.authoritativeFrame, std::chrono::nanoseconds{c.activeElapsedNanoseconds});
        if (due != c.expectedDue) {
            std::cerr << "schedule fixture " << c.label << ": due=" << due
                      << " expected=" << c.expectedDue << '\n';
        }
        EXPECT(due == c.expectedDue);
        const auto deadline = schedule.nextDeadline();
        if (!sameNanoseconds(deadline, c.expectedNextDeadlineNanoseconds)) {
            std::cerr << "schedule fixture " << c.label << ": nextDeadline=" << deadline.count()
                      << " expected=" << c.expectedNextDeadlineNanoseconds << '\n';
        }
        EXPECT(sameNanoseconds(deadline, c.expectedNextDeadlineNanoseconds));
    }
}

void checkDeadlineMatrix()
{
    // Independent rational oracle across slots 1..600: one ns before each
    // deadline arrives nothing and keeps the same next deadline; at the
    // deadline the due count follows Drop/Slowdown and nextSlot updates.
    for (std::int64_t slot = 1; slot <= 600; ++slot) {
        const std::int64_t deadline = oracleDeadline(slot);
        for (bool drop : {true, false}) {
            // A schedule armed for this slot: 1 ns before does nothing and keeps
            // the exact deadline; at the deadline it reports one due frame.
            FrameSchedule armed(handlingFor(drop));
            if (slot > 1) {
                EXPECT(armed.due(0, std::chrono::nanoseconds{oracleDeadline(slot - 1)}) > 0);
            }
            EXPECT(sameNanoseconds(armed.nextDeadline(),
                                   std::chrono::nanoseconds{deadline}));
            EXPECT(armed.due(slot - 1, std::chrono::nanoseconds{deadline - 1}) == 0);
            EXPECT(sameNanoseconds(armed.nextDeadline(),
                                   std::chrono::nanoseconds{deadline}));
            const Frame armedDue =
                armed.due(slot - 1, std::chrono::nanoseconds{deadline});
            if (armedDue != 1) {
                std::cerr << "slot=" << slot << " drop=" << drop << " due=" << armedDue
                          << " expected=1\n";
            }
            EXPECT(armedDue == 1);
            EXPECT(sameNanoseconds(armed.nextDeadline(), oracleDeadline(slot + 1)));

            // From the base frame 0, Drop skips directly to min(slot, 600)
            // while Slowdown reports exactly one due frame.
            FrameSchedule fresh(handlingFor(drop));
            EXPECT(sameNanoseconds(fresh.nextDeadline(), oracleDeadline(1)));
            const Frame expectedDue = drop ? slot : 1;
            const Frame due = fresh.due(0, std::chrono::nanoseconds{deadline});
            if (due != expectedDue) {
                std::cerr << "slot=" << slot << " drop=" << drop << " due=" << due
                          << " expected=" << expectedDue << '\n';
            }
            EXPECT(due == expectedDue);
            EXPECT(sameNanoseconds(fresh.nextDeadline(), oracleDeadline(slot + 1)));
        }
    }

    // Sequential run: each slot wakes exactly once with the authoritative frame
    // already at slot - 1, so both modes report one frame due.
    for (bool drop : {true, false}) {
        FrameSchedule schedule(handlingFor(drop));
        Frame authoritative = 0;
        for (std::int64_t slot = 1; slot <= 600; ++slot) {
            const std::int64_t deadline = oracleDeadline(slot);
            EXPECT(schedule.due(authoritative, std::chrono::nanoseconds{deadline - 1}) == 0);
            EXPECT(sameNanoseconds(schedule.nextDeadline(), std::chrono::nanoseconds{deadline}));
            const Frame due = schedule.due(authoritative, std::chrono::nanoseconds{deadline});
            EXPECT(due == 1);
            authoritative += due;
            EXPECT(authoritative == slot);
            EXPECT(sameNanoseconds(schedule.nextDeadline(), oracleDeadline(slot + 1)));
        }
        EXPECT(authoritative == 600);
        EXPECT(schedule.due(authoritative, 12'500'000'000ns) == 0);
        EXPECT(schedule.due(authoritative, std::chrono::nanoseconds::max()) == 0);
        EXPECT(sameNanoseconds(schedule.nextDeadline(), oracleDeadline(601)));
    }
}

void checkRearmAndOvershoot()
{
    FrameSchedule schedule(FrameHandling::Drop);
    EXPECT(sameNanoseconds(schedule.nextDeadline(), 16'666'667ns));
    EXPECT(schedule.due(0, 16'666'666ns) == 0);
    EXPECT(sameNanoseconds(schedule.nextDeadline(), 16'666'667ns));
    EXPECT(schedule.due(0, 16'666'667ns) == 1);
    EXPECT(sameNanoseconds(schedule.nextDeadline(), 33'333'334ns));
    // A late second deadline skips directly to its slot in Drop mode.
    EXPECT(schedule.due(1, 33'333'334ns) == 1);
    EXPECT(schedule.due(2, 1'000'000'000ns) == 58);
    EXPECT(schedule.due(60, 1'000'000'000ns) == 0);
    EXPECT(sameNanoseconds(schedule.nextDeadline(), 1'016'666'667ns));

    FrameSchedule drop(FrameHandling::Drop);
    EXPECT(drop.due(0, 12'500'000'000ns) == 600);
    EXPECT(sameNanoseconds(drop.nextDeadline(), 12'516'666'667ns));
    EXPECT(drop.due(600, 13'000'000'000ns) == 0);
    EXPECT(sameNanoseconds(drop.nextDeadline(), 12'516'666'667ns));

    FrameSchedule slow(FrameHandling::Slowdown);
    EXPECT(slow.due(0, 12'500'000'000ns) == 1);
    EXPECT(sameNanoseconds(slow.nextDeadline(), 12'516'666'667ns));
    // Same elapsed time is early for the next slot (751): no extra advance.
    EXPECT(slow.due(1, 12'500'000'000ns) == 0);
    EXPECT(sameNanoseconds(slow.nextDeadline(), 12'516'666'667ns));
    EXPECT(slow.due(1, 12'516'666'667ns) == 1);
    EXPECT(sameNanoseconds(slow.nextDeadline(), oracleDeadline(752)));

    FrameSchedule heldDrop(FrameHandling::Drop);
    EXPECT(heldDrop.due(600, 1'000'000'000ns) == 0);
    EXPECT(sameNanoseconds(heldDrop.nextDeadline(), oracleDeadline(1)));
    FrameSchedule heldSlow(FrameHandling::Slowdown);
    EXPECT(heldSlow.due(600, 1'000'000'000ns) == 0);
    EXPECT(sameNanoseconds(heldSlow.nextDeadline(), oracleDeadline(1)));

    // An authoritative frame already ahead of the Drop target returns 0 but
    // still consumes the due slot (next deadline becomes slot 61).
    FrameSchedule ahead(FrameHandling::Drop);
    EXPECT(ahead.due(100, 1'000'000'000ns) == 0);
    EXPECT(sameNanoseconds(ahead.nextDeadline(), 1'016'666'667ns));
}

void checkFractionalPauseAndNegativeElapsed()
{
    for (bool drop : {true, false}) {
        FrameSchedule schedule(handlingFor(drop));
        const auto elapsed =
            std::chrono::nanoseconds{chaos::simulation::fixtures::fractionalSlotElapsedNanoseconds};
        const Frame due = schedule.due(0, elapsed);
        EXPECT(due == (drop ? 45 : 1));
        EXPECT(sameNanoseconds(
            schedule.nextDeadline(),
            chaos::simulation::fixtures::fractionalSlotNextDeadlineNanoseconds));
        const Frame frameAfterDue = due;
        // Active time frozen while paused: no due frame and no deadline move.
        EXPECT(schedule.due(frameAfterDue, elapsed) == 0);
        EXPECT(schedule.due(frameAfterDue, 760'000'000ns) == 0);
        EXPECT(sameNanoseconds(
            schedule.nextDeadline(),
            chaos::simulation::fixtures::fractionalSlotNextDeadlineNanoseconds));
        // Resume at the exact next deadline: one more due frame in both modes.
        EXPECT(schedule.due(frameAfterDue, 766'666'667ns) == 1);
        EXPECT(sameNanoseconds(schedule.nextDeadline(), oracleDeadline(47)));
    }

    FrameSchedule schedule(FrameHandling::Drop);
    EXPECT(schedule.due(0, std::chrono::nanoseconds::min()) == 0);
    EXPECT(schedule.due(0, -1ns) == 0);
    EXPECT(sameNanoseconds(schedule.nextDeadline(), oracleDeadline(1)));
}

void checkHugeElapsed()
{
    const auto maxElapsed = std::chrono::nanoseconds::max();
    FrameSchedule drop(FrameHandling::Drop);
    EXPECT(drop.due(0, maxElapsed) == 600);
    EXPECT(drop.nextDeadline().count() == chaos::simulation::fixtures::maxNanoseconds);
    EXPECT(drop.due(600, maxElapsed) == 0);
    EXPECT(drop.nextDeadline().count() == chaos::simulation::fixtures::maxNanoseconds);

    FrameSchedule slow(FrameHandling::Slowdown);
    EXPECT(slow.due(0, maxElapsed) == 1);
    EXPECT(slow.nextDeadline().count() == chaos::simulation::fixtures::maxNanoseconds);
    EXPECT(slow.due(1, maxElapsed) == 0);
    EXPECT(slow.nextDeadline().count() == chaos::simulation::fixtures::maxNanoseconds);
}

// Test-only deterministic virtual-time driver: composes the caller-owned
// schedule with a simulation across Start, fractional slot, same-frame edits,
// pause/resume and Held/new-run reset without sleeping or using Qt timers.
void checkVirtualTimeDriverTrace()
{
    auto created = Simulation::create(
        SimulationConfig{fixtures::referenceResolution, fixtures::referenceAlternating},
        fixtures::referenceAv);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);
    FrameSchedule schedule(FrameHandling::Drop);
    EXPECT(sameNanoseconds(schedule.nextDeadline(),
                           fixtures::scheduleDeadlines[0].deadlineNanoseconds));

    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    EXPECT(simulation.snapshot().phase == RunPhase::Running);
    EXPECT(simulation.snapshot().frame == 0);
    EXPECT(simulation.snapshot().runId == 1);

    // 755 ms is strictly inside slot 45; Drop targets frame 45.
    auto activeElapsed =
        std::chrono::nanoseconds{fixtures::fractionalSlotElapsedNanoseconds};
    const Frame dueAtFraction = schedule.due(simulation.snapshot().frame, activeElapsed);
    EXPECT(dueAtFraction == 45);
    EXPECT(sameNanoseconds(schedule.nextDeadline(),
                           fixtures::fractionalSlotNextDeadlineNanoseconds));
    EXPECT(simulation.advance(dueAtFraction).outcome == Outcome::Applied);
    EXPECT(simulation.snapshot().frame == 45);
    EXPECT(simulation.snapshot().phase == RunPhase::Running);

    // Same-frame edits preserve phase/frame and leave the pending deadline alone.
    EXPECT(simulation.apply(Command::setAv(1.0)).outcome == Outcome::Applied);
    EXPECT(simulation.apply(Command::setResolution(5)).outcome == Outcome::Applied);
    EXPECT(simulation.snapshot().frame == 45);
    EXPECT(simulation.snapshot().phase == RunPhase::Running);
    EXPECT(sameNanoseconds(schedule.nextDeadline(),
                           fixtures::fractionalSlotNextDeadlineNanoseconds));
    EXPECT(schedule.due(simulation.snapshot().frame, activeElapsed) == 0);

    // Pause freezes active time; the fractional slot and deadline stay put.
    EXPECT(simulation.apply(Command::pause()).outcome == Outcome::Applied);
    EXPECT(simulation.snapshot().phase == RunPhase::Paused);
    const auto pausedElapsed = activeElapsed;
    EXPECT(schedule.due(simulation.snapshot().frame, pausedElapsed) == 0);
    EXPECT(sameNanoseconds(schedule.nextDeadline(),
                           fixtures::fractionalSlotNextDeadlineNanoseconds));

    // Resume excludes the pause and the next deadline advances exactly one frame.
    EXPECT(simulation.apply(Command::resume()).outcome == Outcome::Applied);
    EXPECT(simulation.snapshot().phase == RunPhase::Running);
    EXPECT(sameNanoseconds(schedule.nextDeadline(),
                           fixtures::fractionalSlotNextDeadlineNanoseconds));
    const Frame dueAfterResume =
        schedule.due(simulation.snapshot().frame, schedule.nextDeadline());
    EXPECT(dueAfterResume == 1);
    EXPECT(simulation.advance(dueAfterResume).outcome == Outcome::Applied);
    EXPECT(simulation.snapshot().frame == 46);
    EXPECT(sameNanoseconds(schedule.nextDeadline(), oracleDeadline(47)));

    // Drive every next deadline deterministically until the Held endpoint.
    Frame expectedFrame = simulation.snapshot().frame;
    while (simulation.snapshot().phase == RunPhase::Running) {
        const auto deadline = schedule.nextDeadline();
        const Frame dueFrames = schedule.due(simulation.snapshot().frame, deadline);
        EXPECT(dueFrames == 1);
        if (dueFrames != 1)
            break;
        EXPECT(simulation.advance(dueFrames).outcome == Outcome::Applied);
        ++expectedFrame;
        EXPECT(simulation.snapshot().frame == expectedFrame);
    }
    EXPECT(expectedFrame == 600);
    EXPECT(sameNanoseconds(schedule.nextDeadline(), oracleDeadline(601)));

    const auto held = simulation.snapshot();
    const auto &expectedFinal = fixtures::referenceTrace.back().state;
    EXPECT(held.phase == RunPhase::Held);
    EXPECT(held.runId == expectedFinal.runId);
    EXPECT(held.frame == expectedFinal.frame);
    EXPECT(held.av == expectedFinal.av);
    EXPECT(held.resolution == expectedFinal.resolution);
    EXPECT(held.alternating == expectedFinal.alternating);
    const SourcePhase expectedSourcePhase =
        expectedFinal.sourcePhase == fixtures::FixtureSourcePhase::Visible
            ? SourcePhase::Visible
            : SourcePhase::Complementary;
    EXPECT(held.sourcePhase == expectedSourcePhase);
    EXPECT(std::abs(held.sourceX - expectedFinal.sourceX) <= 1e-9);
    EXPECT(held.waves.size() == expectedFinal.waveCount);

    // A new run resets the active time and schedule to slot 1.
    schedule = FrameSchedule(FrameHandling::Drop);
    activeElapsed = 0ns;
    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    EXPECT(simulation.snapshot().runId == 2);
    EXPECT(simulation.snapshot().phase == RunPhase::Running);
    EXPECT(simulation.snapshot().frame == 0);
    EXPECT(sameNanoseconds(schedule.nextDeadline(),
                           fixtures::scheduleDeadlines[0].deadlineNanoseconds));
    EXPECT(schedule.due(0, activeElapsed) == 0);
    EXPECT(sameNanoseconds(schedule.nextDeadline(),
                           fixtures::scheduleDeadlines[0].deadlineNanoseconds));
    EXPECT(schedule.due(0, schedule.nextDeadline()) == 1);
}

} // namespace

int main()
{
    checkGoldenFixtures();
    checkDeadlineMatrix();
    checkRearmAndOvershoot();
    checkFractionalPauseAndNegativeElapsed();
    checkHugeElapsed();
    checkVirtualTimeDriverTrace();

    if (failures != 0) {
        std::cerr << failures << " schedule check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "schedule-test: all checks passed\n";
    return EXIT_SUCCESS;
}
