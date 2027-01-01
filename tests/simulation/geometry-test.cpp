// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "../../src/simulation/internal/geometry.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <type_traits>
#include <vector>

namespace {

constexpr std::int64_t oracleFramesPerSecond = 60;
constexpr std::int64_t oracleFinalFrame = 600;
constexpr double tolerance = 1e-9;

static_assert(std::is_same_v<chaos::simulation::Frame, std::int64_t>,
              "Frame must be a signed 64-bit integer");

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "geometry-test.cpp:" << line << ": check failed: " << expression << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)

bool near(double actual, double expected)
{
    return std::abs(actual - expected) <= tolerance;
}

std::int64_t oracleCount(std::int64_t boundedFrame, int effectiveResolution)
{
    // Count shells directly from the specification predicate k >= 0 &&
    // 60 * k < N * frame rather than repeating the implementation's ceiling.
    std::int64_t count = 0;
    for (std::int64_t k = 0; oracleFramesPerSecond * k <
                                 std::int64_t(effectiveResolution) * boundedFrame;
         ++k) {
        ++count;
    }
    return count;
}

void checkGeometry(const chaos::simulation::SimulationGeometry &geometry, std::int64_t frame, double av,
                   int resolution, std::int64_t bounded, int effectiveResolution)
{
    const double time = double(bounded) / double(oracleFramesPerSecond);
    if (!near(geometry.sourceX, av * time)) {
        std::cerr << "frame=" << frame << " av=" << av << " N=" << resolution
                  << " sourceX=" << geometry.sourceX << " expected=" << av * time << '\n';
    }
    EXPECT(near(geometry.sourceX, av * time));

    const std::int64_t count = oracleCount(bounded, effectiveResolution);
    if (geometry.waves.size() != static_cast<std::size_t>(count)) {
        std::cerr << "frame=" << frame << " av=" << av << " N=" << resolution
                  << " count=" << geometry.waves.size() << " expected=" << count << '\n';
    }
    EXPECT(geometry.waves.size() == static_cast<std::size_t>(count));

    for (std::int64_t k = 0; k < static_cast<std::int64_t>(geometry.waves.size()); ++k) {
        const auto &wave = geometry.waves[static_cast<std::size_t>(k)];
        const double emissionTime = double(k) / double(effectiveResolution);
        const double expectedRadius = time - emissionTime;
        const double expectedCenterX = av * emissionTime;
        EXPECT(wave.emission == k);
        EXPECT(wave.resolution == effectiveResolution);
        EXPECT(wave.radius > 0.0);
        if (!near(wave.emissionTime, emissionTime) || !near(wave.centerX, expectedCenterX) ||
            !near(wave.radius, expectedRadius)) {
            std::cerr << "frame=" << frame << " av=" << av << " N=" << resolution << " k=" << k
                      << " emissionTime=" << wave.emissionTime << " expected=" << emissionTime
                      << " centerX=" << wave.centerX << " expected=" << expectedCenterX
                      << " radius=" << wave.radius << " expected=" << expectedRadius << '\n';
        }
        EXPECT(near(wave.emissionTime, emissionTime));
        EXPECT(near(wave.centerX, expectedCenterX));
        EXPECT(near(wave.radius, expectedRadius));
    }
}

void compareGeometryFields(const chaos::simulation::SimulationGeometry &actual,
                           const chaos::simulation::SimulationGeometry &expected, const char *context,
                           std::int64_t frame, double av, int resolution)
{
    if (!near(actual.sourceX, expected.sourceX)) {
        std::cerr << context << ": frame=" << frame << " av=" << av << " N=" << resolution
                  << " sourceX=" << actual.sourceX << " expected=" << expected.sourceX << '\n';
    }
    EXPECT(near(actual.sourceX, expected.sourceX));
    if (actual.waves.size() != expected.waves.size()) {
        std::cerr << context << ": frame=" << frame << " av=" << av << " N=" << resolution
                  << " count=" << actual.waves.size() << " expected=" << expected.waves.size()
                  << '\n';
    }
    EXPECT(actual.waves.size() == expected.waves.size());
    for (std::size_t i = 0; i < actual.waves.size() && i < expected.waves.size(); ++i) {
        const auto &a = actual.waves[i];
        const auto &e = expected.waves[i];
        EXPECT(a.emission == e.emission);
        EXPECT(a.resolution == e.resolution);
        EXPECT(near(a.emissionTime, e.emissionTime));
        EXPECT(near(a.centerX, e.centerX));
        EXPECT(near(a.radius, e.radius));
    }
}

} // namespace

int main()
{
    EXPECT(chaos::simulation::framesPerSecond == oracleFramesPerSecond);
    EXPECT(chaos::simulation::finalFrame == oracleFinalFrame);

    const std::int64_t minimumFrame = std::numeric_limits<chaos::simulation::Frame>::min();
    const std::int64_t maximumFrame = std::numeric_limits<chaos::simulation::Frame>::max();
    const std::vector<double> avs{0.0, 0.5, 1.0, 2.0, 7.25};
    const std::vector<int> resolutions{1, 2, 5, 10};

    for (std::int64_t frame = 0; frame <= oracleFinalFrame; ++frame) {
        for (double av : avs) {
            for (int resolution : resolutions) {
                const auto geometry = chaos::simulation::simulationGeometry(frame, av, resolution);
                checkGeometry(geometry, frame, av, resolution, frame, resolution);
            }

            // The default resolution argument must behave exactly like N = 1.
            const auto defaulted = chaos::simulation::simulationGeometry(frame, av);
            const auto baseline = chaos::simulation::simulationGeometry(frame, av, 1);
            checkGeometry(defaulted, frame, av, 1, frame, 1);
            compareGeometryFields(defaulted, baseline, "default-resolution", frame, av, 1);
        }
    }

    // Boundaries: frame 0 is empty, frame 60 excludes the zero-radius e = 1 shell,
    // and frame 61 admits that boundary shell with a positive radius.
    for (double av : avs) {
        for (int resolution : resolutions) {
            const auto start = chaos::simulation::simulationGeometry(0, av, resolution);
            checkGeometry(start, 0, av, resolution, 0, resolution);
            EXPECT(start.waves.empty());

            const auto oneSecond = chaos::simulation::simulationGeometry(60, av, resolution);
            checkGeometry(oneSecond, 60, av, resolution, 60, resolution);
            const std::size_t expectedOneSecond = static_cast<std::size_t>(resolution);
            EXPECT(oneSecond.waves.size() == expectedOneSecond);
            if (oneSecond.waves.size() == expectedOneSecond && !oneSecond.waves.empty())
                EXPECT(oneSecond.waves.back().emission == resolution - 1);
            for (const auto &wave : oneSecond.waves)
                EXPECT(wave.radius > 0.0);

            const auto justAfter = chaos::simulation::simulationGeometry(61, av, resolution);
            checkGeometry(justAfter, 61, av, resolution, 61, resolution);
            const std::size_t expectedJustAfter = static_cast<std::size_t>(resolution + 1);
            EXPECT(justAfter.waves.size() == expectedJustAfter);
            if (justAfter.waves.size() == expectedJustAfter && !justAfter.waves.empty()) {
                EXPECT(justAfter.waves.back().emission == resolution);
                EXPECT(near(justAfter.waves.back().emissionTime, 1.0));
                EXPECT(near(justAfter.waves.back().radius, 1.0 / oracleFramesPerSecond));
            }
        }
    }

    // Frames outside 0..600 clamp to the endpoints, including the full Frame range.
    for (double av : avs) {
        for (int resolution : resolutions) {
            const std::vector<std::int64_t> beforeStart{minimumFrame, -1000, -10, -1};
            for (std::int64_t frame : beforeStart) {
                const auto geometry = chaos::simulation::simulationGeometry(frame, av, resolution);
                checkGeometry(geometry, frame, av, resolution, 0, resolution);
                EXPECT(geometry.waves.empty());
                EXPECT(geometry.sourceX == 0.0);
            }
            const std::vector<std::int64_t> afterEnd{601, 700, 100000, maximumFrame};
            for (std::int64_t frame : afterEnd) {
                const auto geometry = chaos::simulation::simulationGeometry(frame, av, resolution);
                checkGeometry(geometry, frame, av, resolution, oracleFinalFrame, resolution);
            }
            const auto held = chaos::simulation::simulationGeometry(600, 0.5, resolution);
            const std::size_t expectedHeld = static_cast<std::size_t>(10 * resolution);
            EXPECT(held.waves.size() == expectedHeld);
            EXPECT(near(held.sourceX, 5.0));
            if (held.waves.size() == expectedHeld && !held.waves.empty()) {
                EXPECT(held.waves.front().emission == 0);
                EXPECT(held.waves.back().emission == 10 * resolution - 1);
                EXPECT(near(held.waves.front().radius, 10.0));
                EXPECT(near(held.waves.back().radius,
                            10.0 - double(10 * resolution - 1) / resolution));
            }
        }
    }

    // Resolution below baseline falls back to N = 1 for both count and stored resolution,
    // including at clamped and out-of-range frames.
    const std::vector<std::int64_t> fallbackFrames{minimumFrame, -100, -1, 0, 90, 600, 601, maximumFrame};
    for (double av : avs) {
        for (std::int64_t frame : fallbackFrames) {
            const std::int64_t bounded =
                frame < 0 ? 0 : (frame > oracleFinalFrame ? oracleFinalFrame : frame);
            const auto baseline = chaos::simulation::simulationGeometry(frame, av, 1);
            checkGeometry(baseline, frame, av, 1, bounded, 1);
            const auto defaulted = chaos::simulation::simulationGeometry(frame, av);
            checkGeometry(defaulted, frame, av, 1, bounded, 1);
            compareGeometryFields(defaulted, baseline, "default-resolution-clamped", frame, av, 1);
            for (int invalid : {0, -1, -25}) {
                const auto fallback = chaos::simulation::simulationGeometry(frame, av, invalid);
                checkGeometry(fallback, frame, av, invalid, bounded, 1);
                compareGeometryFields(fallback, baseline, "resolution-fallback", frame, av, invalid);
            }
        }
    }

    if (failures != 0) {
        std::cerr << failures << " geometry check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "geometry-test: all checks passed\n";
    return EXIT_SUCCESS;
}
