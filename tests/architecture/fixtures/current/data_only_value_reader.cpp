// Live P2 value-only reader: compiles and runs with only
// src/simulation/values/include and checks all 13 approved Simulation
// observation value types, their member types, defaults and enumerator values.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/values/geometry.h"
#include "chaos/simulation/values/roles.h"
#include "chaos/simulation/values/snapshot.h"
#include "chaos/simulation/values/startup.h"

#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

using namespace chaos::simulation;

static_assert(std::is_same_v<Frame, std::int64_t>,
              "Frame must remain a signed 64-bit integer");
static_assert(framesPerSecond == 60, "framesPerSecond must remain 60");
static_assert(finalFrame == 600, "finalFrame must remain 600");

// WaveGeometry member types and default member initializers.
static_assert(std::is_same_v<decltype(WaveGeometry::emission), Frame>);
static_assert(std::is_same_v<decltype(WaveGeometry::centerX), double>);
static_assert(std::is_same_v<decltype(WaveGeometry::radius), double>);
static_assert(std::is_same_v<decltype(WaveGeometry::resolution), int>);
static_assert(std::is_same_v<decltype(WaveGeometry::emissionTime), double>);
static_assert(WaveGeometry{}.resolution == 1, "WaveGeometry.resolution default changed");
static_assert(WaveGeometry{}.emissionTime == 0.0, "WaveGeometry.emissionTime default changed");
constexpr WaveGeometry sampleWave{2, 1.5, 0.25, 5, 0.4};
static_assert(sampleWave.emission == 2, "WaveGeometry.emission changed");
static_assert(sampleWave.centerX == 1.5, "WaveGeometry.centerX changed");
static_assert(sampleWave.radius == 0.25, "WaveGeometry.radius changed");
static_assert(sampleWave.resolution == 5, "WaveGeometry.resolution changed");
static_assert(sampleWave.emissionTime == 0.4, "WaveGeometry.emissionTime changed");

// Role enumerators and their values.
static_assert(static_cast<int>(SourceRole::Chosen) == 0);
static_assert(static_cast<int>(SourceRole::Paired) == 1);
static_assert(static_cast<int>(ShellRole::Chosen) == 0);
static_assert(static_cast<int>(ShellRole::Paired) == 1);
static_assert(static_cast<int>(ShellRole::Hidden) == 2);

// Snapshot and SourcePhase members and enumerators.
static_assert(std::is_same_v<decltype(Snapshot::runId), std::uint64_t>);
static_assert(std::is_same_v<decltype(Snapshot::revision), std::uint64_t>);
static_assert(std::is_same_v<decltype(Snapshot::phase), RunPhase>);
static_assert(std::is_same_v<decltype(Snapshot::frame), Frame>);
static_assert(std::is_same_v<decltype(Snapshot::av), double>);
static_assert(std::is_same_v<decltype(Snapshot::resolution), int>);
static_assert(std::is_same_v<decltype(Snapshot::alternating), bool>);
static_assert(std::is_same_v<decltype(Snapshot::sourcePhase), SourcePhase>);
static_assert(std::is_same_v<decltype(Snapshot::sourceX), double>);
static_assert(std::is_same_v<decltype(Snapshot::waves), std::vector<WaveGeometry>>);
static_assert(static_cast<int>(RunPhase::Stopped) == 0);
static_assert(static_cast<int>(RunPhase::Running) == 1);
static_assert(static_cast<int>(RunPhase::Paused) == 2);
static_assert(static_cast<int>(RunPhase::Held) == 3);
static_assert(static_cast<int>(SourcePhase::Visible) == 0);
static_assert(static_cast<int>(SourcePhase::Complementary) == 1);

// Classification member types.
static_assert(std::is_same_v<decltype(Classification::source), SourceRole>);
static_assert(std::is_same_v<decltype(Classification::shells), std::vector<ShellRole>>);

// Startup value member types, defaults and enumerators.
static_assert(static_cast<int>(FrameHandling::Drop) == 0);
static_assert(static_cast<int>(FrameHandling::Slowdown) == 1);
static_assert(std::is_same_v<decltype(SimulationConfig::resolution), int>);
static_assert(std::is_same_v<decltype(SimulationConfig::alternatingExistence), bool>);
static_assert(SimulationConfig{}.resolution == 1, "SimulationConfig.resolution default changed");
static_assert(!SimulationConfig{}.alternatingExistence,
              "SimulationConfig.alternatingExistence default changed");
static_assert(std::is_same_v<decltype(DisplaySettings::previewCount), int>);
static_assert(std::is_same_v<decltype(DisplaySettings::complementaryDisplay), bool>);
static_assert(DisplaySettings{}.previewCount == 4, "DisplaySettings.previewCount default changed");
static_assert(!DisplaySettings{}.complementaryDisplay,
              "DisplaySettings.complementaryDisplay default changed");
static_assert(std::is_same_v<decltype(StartupSettings::simulation), SimulationConfig>);
static_assert(std::is_same_v<decltype(StartupSettings::frameHandling), FrameHandling>);
static_assert(std::is_same_v<decltype(StartupSettings::display), DisplaySettings>);
static_assert(StartupSettings{}.simulation.resolution == 1,
              "StartupSettings.simulation default changed");
static_assert(!StartupSettings{}.simulation.alternatingExistence,
              "StartupSettings.simulation.alternation default changed");
static_assert(StartupSettings{}.frameHandling == FrameHandling::Drop,
              "StartupSettings.frameHandling default changed");
static_assert(StartupSettings{}.display.previewCount == 4,
              "StartupSettings.display default changed");
static_assert(!StartupSettings{}.display.complementaryDisplay,
              "StartupSettings.display complementary default changed");
static_assert(std::is_same_v<decltype(StartupDiagnostic::field), std::string>);
static_assert(std::is_same_v<decltype(StartupDiagnostic::code), std::string>);

int main()
{
    const Snapshot defaultSnapshot{};
    const Classification defaultClassification{};
    const StartupDiagnostic defaultDiagnostic{};
    const bool defaultsIntact =
        defaultSnapshot.runId == 0 && defaultSnapshot.revision == 0 &&
        defaultSnapshot.phase == RunPhase::Stopped && defaultSnapshot.frame == 0 &&
        defaultSnapshot.av == 0.0 && defaultSnapshot.resolution == 1 &&
        !defaultSnapshot.alternating &&
        defaultSnapshot.sourcePhase == SourcePhase::Visible &&
        defaultSnapshot.sourceX == 0.0 && defaultSnapshot.waves.empty() &&
        defaultClassification.source == SourceRole::Chosen &&
        defaultClassification.shells.empty() &&
        defaultDiagnostic.field.empty() && defaultDiagnostic.code.empty();

    Snapshot snapshot;
    snapshot.runId = 1;
    snapshot.revision = 2;
    snapshot.phase = RunPhase::Running;
    snapshot.frame = 60;
    snapshot.av = 0.5;
    snapshot.resolution = 5;
    snapshot.alternating = true;
    snapshot.sourcePhase = SourcePhase::Complementary;
    snapshot.sourceX = 0.5;
    snapshot.waves.push_back(sampleWave);

    Classification classification;
    classification.source = SourceRole::Chosen;
    classification.shells.push_back(ShellRole::Paired);
    classification.shells.push_back(ShellRole::Hidden);

    SimulationConfig simulation;
    simulation.resolution = 2;
    simulation.alternatingExistence = true;
    DisplaySettings display;
    display.previewCount = 5;
    display.complementaryDisplay = true;
    StartupSettings startup;
    startup.simulation = simulation;
    startup.frameHandling = FrameHandling::Slowdown;
    startup.display = display;
    const StartupDiagnostic diagnostic{"resolution", "invalid-value"};

    const bool valuesIntact =
        snapshot.runId == 1 && snapshot.revision == 2 &&
        snapshot.phase == RunPhase::Running && snapshot.frame == 60 &&
        snapshot.av == 0.5 && snapshot.resolution == 5 &&
        snapshot.alternating && snapshot.sourcePhase == SourcePhase::Complementary &&
        snapshot.sourceX == 0.5 && snapshot.waves.size() == 1 &&
        classification.source == SourceRole::Chosen &&
        classification.shells.size() == 2 &&
        classification.shells[0] == ShellRole::Paired &&
        classification.shells[1] == ShellRole::Hidden &&
        startup.simulation.resolution == 2 &&
        startup.simulation.alternatingExistence && startup.display.previewCount == 5 &&
        startup.display.complementaryDisplay &&
        startup.frameHandling == FrameHandling::Slowdown &&
        diagnostic.field == "resolution" && diagnostic.code == "invalid-value";
    return defaultsIntact && valuesIntact ? 0 : 1;
}
