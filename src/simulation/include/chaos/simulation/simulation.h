// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/snapshot.h"
#include "chaos/simulation/startup.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace chaos::simulation {

enum class CommandType { Start, Pause, Resume, Stop, SetAv, SetResolution };

// One semantic command. SetAv uses `value`; SetResolution uses `resolution`.
struct Command
{
    CommandType type = CommandType::Start;
    double value = 0.0;
    int resolution = 1;

    static Command start() { return Command{CommandType::Start}; }
    static Command pause() { return Command{CommandType::Pause}; }
    static Command resume() { return Command{CommandType::Resume}; }
    static Command stop() { return Command{CommandType::Stop}; }
    static Command setAv(double av) { return Command{CommandType::SetAv, av, 1}; }
    static Command setResolution(int level)
    {
        return Command{CommandType::SetResolution, 0.0, level};
    }
};

enum class Outcome { Applied, Unchanged, Rejected };

struct ApplyResult
{
    Outcome outcome = Outcome::Unchanged;
    std::uint64_t revision = 0;
    std::string reason; // stable rejection code; empty for Applied/Unchanged
};

// Stable diagnostic codes: "invalid-av" (field "av") and
// "invalid-resolution" (field "resolution").
struct SimulationDiagnostic
{
    std::string field;
    std::string code;
};

class Simulation;
struct SimulationCreateResult;

// Validates the simulation configuration (resolution 1, 2, 5 or 10; baseline
// 1 is accepted for startup configuration) and the initial finite, nonnegative
// AV. Returns an empty vector when valid.
std::vector<SimulationDiagnostic> validate(const SimulationConfig &config, double initialAv);

// One deterministic, Qt-free run state. All changes go through apply/advance;
// snapshots are owned values independent of later mutations and lifetime.
class Simulation
{
public:
    static SimulationCreateResult create(const SimulationConfig &config, double initialAv);

    ApplyResult apply(const Command &command);
    ApplyResult advance(Frame frames);
    Snapshot snapshot() const;

private:
    Simulation(const SimulationConfig &config, double initialAv);
    ApplyResult reject(const char *reason) const;
    ApplyResult applied();
    ApplyResult unchanged() const;

    std::uint64_t runId_ = 0;
    std::uint64_t revision_ = 0;
    RunPhase phase_ = RunPhase::Stopped;
    Frame frame_ = 0;
    double av_ = 0.0;
    int resolution_ = 1;
    bool alternating_ = false;
};

struct SimulationCreateResult
{
    std::optional<Simulation> simulation;
    std::vector<SimulationDiagnostic> diagnostics;
};

} // namespace chaos::simulation
