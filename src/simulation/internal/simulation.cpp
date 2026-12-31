// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/simulation.h"

#include "chaos/simulation/geometry.h"
#include "chaos/source_interaction/boundary.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace chaos::simulation {
namespace {

bool validConfigResolution(int resolution)
{
    return resolution == 1 || resolution == 2 || resolution == 5 || resolution == 10;
}

bool validCommandResolution(int resolution)
{
    return resolution == 2 || resolution == 5 || resolution == 10;
}

bool validAv(double av)
{
    return std::isfinite(av) && av >= 0.0;
}

SourcePhase sourcePhaseFor(Frame frame, bool alternating)
{
    if (!alternating)
        return SourcePhase::Visible;
    const Frame bounded = std::clamp<Frame>(frame, 0, finalFrame);
    return (bounded / framesPerSecond) % 2 == 0 ? SourcePhase::Visible
                                                 : SourcePhase::Complementary;
}

} // namespace

std::vector<SimulationDiagnostic> validate(const SimulationConfig &config, double initialAv)
{
    std::vector<SimulationDiagnostic> diagnostics;
    if (!validConfigResolution(config.resolution))
        diagnostics.push_back({"resolution", "invalid-resolution"});
    if (!validAv(initialAv))
        diagnostics.push_back({"av", "invalid-av"});
    return diagnostics;
}

SimulationCreateResult Simulation::create(const SimulationConfig &config, double initialAv)
{
    SimulationCreateResult result;
    result.diagnostics = validate(config, initialAv);
    if (!result.diagnostics.empty())
        return result;
    Simulation created(config, initialAv);
    result.simulation.emplace(std::move(created));
    return result;
}

Simulation::Simulation(const SimulationConfig &config, double initialAv)
    : av_(initialAv),
      resolution_(config.resolution),
      alternating_(config.alternatingExistence)
{
}

ApplyResult Simulation::reject(const char *reason) const
{
    return {Outcome::Rejected, revision_, reason};
}

ApplyResult Simulation::applied()
{
    ++revision_;
    return {Outcome::Applied, revision_, {}};
}

ApplyResult Simulation::unchanged() const
{
    return {Outcome::Unchanged, revision_, {}};
}

ApplyResult Simulation::apply(const Command &command)
{
    switch (command.type) {
    case CommandType::Start:
        if (phase_ != RunPhase::Stopped && phase_ != RunPhase::Held)
            return reject("wrong-phase");
        ++runId_;
        phase_ = RunPhase::Running;
        frame_ = 0;
        return applied();

    case CommandType::Pause:
        if (phase_ != RunPhase::Running)
            return reject("wrong-phase");
        phase_ = RunPhase::Paused;
        return applied();

    case CommandType::Resume:
        if (phase_ != RunPhase::Paused)
            return reject("wrong-phase");
        phase_ = RunPhase::Running;
        return applied();

    case CommandType::Stop:
        if (phase_ == RunPhase::Stopped)
            return unchanged();
        phase_ = RunPhase::Stopped;
        frame_ = 0;
        return applied();

    case CommandType::SetAv:
        if (!validAv(command.value))
            return reject("invalid-av");
        if (command.value == av_)
            return unchanged();
        av_ = command.value;
        return applied();

    case CommandType::SetResolution:
        if (!validCommandResolution(command.resolution))
            return reject("invalid-resolution");
        if (command.resolution == resolution_)
            return unchanged();
        resolution_ = command.resolution;
        return applied();
    }
    return reject("wrong-phase");
}

ApplyResult Simulation::advance(Frame frames)
{
    if (phase_ != RunPhase::Running)
        return reject("wrong-phase");
    if (frames <= 0)
        return reject("invalid-count");

    const Frame remaining = finalFrame - frame_;
    if (frames >= remaining) {
        frame_ = finalFrame;
        phase_ = RunPhase::Held;
    } else {
        frame_ += frames;
    }
    return applied();
}

Snapshot Simulation::snapshot() const
{
    // Disabled-interaction reference path: the accepted Source Interaction
    // boundary (chaos::source_interaction) declares only a namespace and no
    // model or calculation API, so no model evaluation occurs here. The
    // single-source simulationGeometry calculation remains authoritative.
    const SimulationGeometry geometry = simulationGeometry(frame_, av_, resolution_);
    Snapshot result;
    result.runId = runId_;
    result.revision = revision_;
    result.phase = phase_;
    result.frame = frame_;
    result.av = av_;
    result.resolution = resolution_;
    result.alternating = alternating_;
    result.sourcePhase = sourcePhaseFor(frame_, alternating_);
    result.sourceX = geometry.sourceX;
    result.waves = geometry.waves;
    return result;
}

} // namespace chaos::simulation
