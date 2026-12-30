// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace chaos::tools {

// Version of the deterministic machine-readable run report.
inline constexpr int reportFormatVersion = 1;

enum class CommandKind { Start, Pause, Resume, Stop, SetAv, SetResolution, Advance };

// One explicit case command. SetAv uses `value`, SetResolution uses
// `resolution`, and Advance uses `frames`.
struct Command
{
    CommandKind kind = CommandKind::Start;
    double value = 0.0;
    int resolution = 1;
    std::int64_t frames = 0;

    static Command start() { return Command{CommandKind::Start}; }
    static Command pause() { return Command{CommandKind::Pause}; }
    static Command resume() { return Command{CommandKind::Resume}; }
    static Command stop() { return Command{CommandKind::Stop}; }
    static Command setAv(double av) { return Command{CommandKind::SetAv, av, 1, 0}; }
    static Command setResolution(int level)
    {
        return Command{CommandKind::SetResolution, 0.0, level, 0};
    }
    static Command advance(std::int64_t count)
    {
        return Command{CommandKind::Advance, 0.0, 1, count};
    }
};

// An explicit, self-contained case. It never reads desktop configuration.
struct Case
{
    std::string caseId;
    double initialAv = 0.0;
    int resolution = 1;
    bool alternating = false;
    bool complementaryDisplay = false;
    std::vector<Command> commands;
};

// Stable field/code validation diagnostic.
struct Diagnostic
{
    std::string field;
    std::string code;
};

enum class Outcome { Applied, Unchanged, Rejected };
enum class RunPhase { Stopped, Running, Paused, Held };
enum class SourcePhase { Visible, Complementary };
enum class SourceRole { Chosen, Paired };
enum class ShellRole { Chosen, Paired, Hidden };

struct WaveObservation
{
    std::int64_t emission = 0;
    double centerX = 0.0;
    double radius = 0.0;
    int resolution = 1;
    double emissionTime = 0.0;
};

// Full owned snapshot observation plus its semantic source and ordered shell
// roles. Complementary display only affects the classified roles.
struct Observation
{
    std::uint64_t runId = 0;
    std::uint64_t revision = 0;
    RunPhase phase = RunPhase::Stopped;
    std::int64_t frame = 0;
    double av = 0.0;
    int resolution = 1;
    bool alternating = false;
    SourcePhase sourcePhase = SourcePhase::Visible;
    double sourceX = 0.0;
    std::vector<WaveObservation> waves;
    SourceRole sourceRole = SourceRole::Chosen;
    std::vector<ShellRole> shellRoles;
};

// Result of one executed command, in receipt order.
struct Step
{
    std::size_t ordinal = 0;
    std::string command;
    Outcome outcome = Outcome::Applied;
    std::string reason;
    Observation observation;
};

struct RunResult
{
    int formatVersion = reportFormatVersion;
    std::string caseId;
    Observation initial;
    std::vector<Step> steps;
    std::vector<Diagnostic> diagnostics;
};

// Validates the whole case before creating a fresh production Simulation. On
// any diagnostic, no simulation is created and no command executes.
RunResult runCase(const Case &scenario);

} // namespace chaos::tools
