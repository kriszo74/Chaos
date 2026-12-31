// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include "shared.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace chaos::tools {
namespace detail {

bool validRunPhase(RunPhase phase)
{
    switch (phase) {
    case RunPhase::Stopped:
    case RunPhase::Running:
    case RunPhase::Paused:
    case RunPhase::Held:
        return true;
    }
    return false;
}

bool validSourcePhase(SourcePhase phase)
{
    switch (phase) {
    case SourcePhase::Visible:
    case SourcePhase::Complementary:
        return true;
    }
    return false;
}

bool validSourceRole(SourceRole role)
{
    switch (role) {
    case SourceRole::Chosen:
    case SourceRole::Paired:
        return true;
    }
    return false;
}

bool validShellRole(ShellRole role)
{
    switch (role) {
    case ShellRole::Chosen:
    case ShellRole::Paired:
    case ShellRole::Hidden:
        return true;
    }
    return false;
}

void validateContinuous(const std::optional<ContinuousExpectation> &expectation,
                        const std::string &field, std::vector<Diagnostic> &diagnostics)
{
    if (!expectation)
        return;
    if (!std::isfinite(expectation->value))
        diagnostics.push_back(diagnosticFor(field + ".value", "non-finite"));
    if (!std::isfinite(expectation->absoluteTolerance) ||
        expectation->absoluteTolerance < 0.0) {
        diagnostics.push_back(
            diagnosticFor(field + ".absoluteTolerance", "invalid-tolerance"));
    }
}

void validateWave(const ExpectedWave &wave, const std::string &field,
                  std::vector<Diagnostic> &diagnostics)
{
    validateContinuous(wave.centerX, field + ".centerX", diagnostics);
    validateContinuous(wave.radius, field + ".radius", diagnostics);
    validateContinuous(wave.emissionTime, field + ".emissionTime", diagnostics);
}

void validateActualObservation(const Observation &actual, std::vector<Diagnostic> &diagnostics)
{
    if (!validRunPhase(actual.phase))
        diagnostics.push_back(diagnosticFor("actual.phase", "invalid-domain"));
    if (!validSourcePhase(actual.sourcePhase))
        diagnostics.push_back(diagnosticFor("actual.sourcePhase", "invalid-domain"));
    if (!validSourceRole(actual.sourceRole))
        diagnostics.push_back(diagnosticFor("actual.sourceRole", "invalid-domain"));
    if (!std::isfinite(actual.av))
        diagnostics.push_back(diagnosticFor("actual.av", "non-finite"));
    if (!std::isfinite(actual.sourceX))
        diagnostics.push_back(diagnosticFor("actual.sourceX", "non-finite"));
    for (std::size_t index = 0; index < actual.waves.size(); ++index) {
        const WaveObservation &wave = actual.waves[index];
        const std::string field = "actual.waves[" + std::to_string(index) + "]";
        if (!std::isfinite(wave.centerX))
            diagnostics.push_back(diagnosticFor(field + ".centerX", "non-finite"));
        if (!std::isfinite(wave.radius))
            diagnostics.push_back(diagnosticFor(field + ".radius", "non-finite"));
        if (!std::isfinite(wave.emissionTime))
            diagnostics.push_back(diagnosticFor(field + ".emissionTime", "non-finite"));
    }
    for (std::size_t index = 0; index < actual.shellRoles.size(); ++index) {
        if (!validShellRole(actual.shellRoles[index]))
            diagnostics.push_back(diagnosticFor(
                "actual.shellRoles[" + std::to_string(index) + "]", "invalid-domain"));
    }
}

Divergence makeExact(const std::string &field, const std::string &expected,
                     const std::string &actual)
{
    Divergence divergence;
    divergence.field = field;
    divergence.expected = expected;
    divergence.actual = actual;
    divergence.hasTolerance = false;
    divergence.tolerance = 0.0;
    return divergence;
}

Divergence makeContinuous(const std::string &field, double expected, double actual,
                          double tolerance)
{
    Divergence divergence;
    divergence.field = field;
    divergence.expected = formatDouble(expected);
    divergence.actual = formatDouble(actual);
    divergence.hasTolerance = true;
    divergence.tolerance = tolerance;
    return divergence;
}

bool compareContinuous(const ContinuousExpectation &expected, double actual,
                       const std::string &field, Divergence &divergence)
{
    if (std::abs(actual - expected.value) <= expected.absoluteTolerance)
        return true;
    divergence = makeContinuous(field, expected.value, actual,
                                expected.absoluteTolerance);
    return false;
}

void validateExpectedObservation(const ExpectedObservation &expected,
                                 const std::string &prefix,
                                 std::vector<Diagnostic> &diagnostics)
{
    if (expected.phase && !validRunPhase(*expected.phase))
        diagnostics.push_back(diagnosticFor(prefix + "phase", "invalid-domain"));
    if (expected.sourcePhase && !validSourcePhase(*expected.sourcePhase))
        diagnostics.push_back(diagnosticFor(prefix + "sourcePhase", "invalid-domain"));
    if (expected.sourceRole && !validSourceRole(*expected.sourceRole))
        diagnostics.push_back(diagnosticFor(prefix + "sourceRole", "invalid-domain"));
    if (expected.shellRoles) {
        for (std::size_t index = 0; index < expected.shellRoles->size(); ++index) {
            if (!validShellRole((*expected.shellRoles)[index])) {
                diagnostics.push_back(diagnosticFor(
                    prefix + "shellRoles[" + std::to_string(index) + "]",
                    "invalid-domain"));
            }
        }
    }
    validateContinuous(expected.av, prefix + "av", diagnostics);
    validateContinuous(expected.sourceX, prefix + "sourceX", diagnostics);
    if (expected.waves) {
        for (std::size_t index = 0; index < expected.waves->size(); ++index) {
            validateWave((*expected.waves)[index],
                         prefix + "waves[" + std::to_string(index) + "]", diagnostics);
        }
    }
}

} // namespace detail

CompareResult compare(const ExpectedObservation &expected, const Observation &actual)
{
    CompareResult result;

    std::vector<Diagnostic> diagnostics;
    detail::validateExpectedObservation(expected, "", diagnostics);
    detail::validateActualObservation(actual, diagnostics);
    if (!diagnostics.empty()) {
        result.matched = false;
        result.diagnostics = std::move(diagnostics);
        return result;
    }

    const auto mismatch = [&](const Divergence &divergence) {
        result.matched = false;
        result.divergence = divergence;
        return result;
    };

    if (expected.runId &&
        *expected.runId != actual.runId)
        return mismatch(detail::makeExact(
            "runId", std::to_string(*expected.runId), std::to_string(actual.runId)));
    if (expected.revision &&
        *expected.revision != actual.revision)
        return mismatch(detail::makeExact(
            "revision", std::to_string(*expected.revision),
            std::to_string(actual.revision)));
    if (expected.phase && *expected.phase != actual.phase)
        return mismatch(detail::makeExact("phase",
                                          detail::phaseText(*expected.phase),
                                          detail::phaseText(actual.phase)));
    if (expected.frame && *expected.frame != actual.frame)
        return mismatch(detail::makeExact(
            "frame", std::to_string(*expected.frame), std::to_string(actual.frame)));
    if (expected.av) {
        Divergence divergence;
        if (!detail::compareContinuous(*expected.av, actual.av, "av", divergence))
            return mismatch(divergence);
    }
    if (expected.resolution && *expected.resolution != actual.resolution)
        return mismatch(detail::makeExact(
            "resolution", std::to_string(*expected.resolution),
            std::to_string(actual.resolution)));
    if (expected.alternating && *expected.alternating != actual.alternating)
        return mismatch(detail::makeExact(
            "alternating", *expected.alternating ? "true" : "false",
            actual.alternating ? "true" : "false"));
    if (expected.sourcePhase && *expected.sourcePhase != actual.sourcePhase)
        return mismatch(detail::makeExact(
            "sourcePhase", detail::sourcePhaseText(*expected.sourcePhase),
            detail::sourcePhaseText(actual.sourcePhase)));
    if (expected.sourceX) {
        Divergence divergence;
        if (!detail::compareContinuous(*expected.sourceX, actual.sourceX, "sourceX",
                                       divergence))
            return mismatch(divergence);
    }
    if (expected.waveCount && *expected.waveCount != actual.waves.size())
        return mismatch(detail::makeExact(
            "waveCount", std::to_string(*expected.waveCount),
            std::to_string(actual.waves.size())));
    if (expected.waves) {
        if (expected.waves->size() != actual.waves.size())
            return mismatch(detail::makeExact(
                "waves", std::to_string(expected.waves->size()),
                std::to_string(actual.waves.size())));
        for (std::size_t index = 0; index < expected.waves->size(); ++index) {
            const ExpectedWave &waveExpected = (*expected.waves)[index];
            const WaveObservation &waveActual = actual.waves[index];
            const std::string field =
                "waves[" + std::to_string(index) + "]";
            if (waveExpected.emission &&
                *waveExpected.emission != waveActual.emission)
                return mismatch(detail::makeExact(
                    field + ".emission", std::to_string(*waveExpected.emission),
                    std::to_string(waveActual.emission)));
            if (waveExpected.centerX) {
                Divergence divergence;
                if (!detail::compareContinuous(*waveExpected.centerX,
                                               waveActual.centerX,
                                               field + ".centerX", divergence))
                    return mismatch(divergence);
            }
            if (waveExpected.radius) {
                Divergence divergence;
                if (!detail::compareContinuous(*waveExpected.radius,
                                               waveActual.radius,
                                               field + ".radius", divergence))
                    return mismatch(divergence);
            }
            if (waveExpected.resolution &&
                *waveExpected.resolution != waveActual.resolution)
                return mismatch(detail::makeExact(
                    field + ".resolution",
                    std::to_string(*waveExpected.resolution),
                    std::to_string(waveActual.resolution)));
            if (waveExpected.emissionTime) {
                Divergence divergence;
                if (!detail::compareContinuous(*waveExpected.emissionTime,
                                               waveActual.emissionTime,
                                               field + ".emissionTime", divergence))
                    return mismatch(divergence);
            }
        }
    }
    if (expected.sourceRole && *expected.sourceRole != actual.sourceRole)
        return mismatch(detail::makeExact(
            "sourceRole", detail::sourceRoleText(*expected.sourceRole),
            detail::sourceRoleText(actual.sourceRole)));
    if (expected.shellRoles) {
        const std::size_t common =
            std::min(expected.shellRoles->size(), actual.shellRoles.size());
        for (std::size_t index = 0; index < common; ++index) {
            const ShellRole roleExpected = (*expected.shellRoles)[index];
            const ShellRole roleActual = actual.shellRoles[index];
            if (roleExpected != roleActual)
                return mismatch(detail::makeExact(
                    "shellRoles[" + std::to_string(index) + "]",
                    detail::shellRoleText(roleExpected),
                    detail::shellRoleText(roleActual)));
        }
        if (expected.shellRoles->size() != actual.shellRoles.size())
            return mismatch(detail::makeExact(
                "shellRoles", std::to_string(expected.shellRoles->size()),
                std::to_string(actual.shellRoles.size())));
    }
    result.matched = true;
    return result;
}

} // namespace chaos::tools
