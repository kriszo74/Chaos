// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"

#include "../simulation/fixtures.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace {

namespace fixtures = chaos::simulation::fixtures;

using chaos::interaction::CallbackToken;
using chaos::interaction::FrameHandling;
using chaos::interaction::FrameView;
using chaos::interaction::HitTarget;
using chaos::interaction::PointerAction;
using chaos::interaction::PointerButton;
using chaos::interaction::PointerInput;
using chaos::interaction::Quaternion;
using chaos::interaction::RunPhase;
using chaos::interaction::Session;
using chaos::interaction::SessionDispatchResult;
using chaos::interaction::SessionEffects;
using chaos::interaction::SessionInput;
using chaos::interaction::SessionOutcome;
using chaos::interaction::ShellRole;
using chaos::interaction::Snapshot;
using chaos::interaction::SourcePhase;
using chaos::interaction::SourceRole;
using chaos::interaction::StartupDiagnostic;
using chaos::interaction::StartupSettings;
using chaos::interaction::TimerAction;
using chaos::interaction::WaveGeometry;
using chaos::interaction::WheelInput;

using Clock = std::chrono::nanoseconds;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "session-test.cpp:" << line << ": check failed: " << expression << '\n';
}

void expectNear(double actual, double expected, double tolerance, const char *label, int line)
{
    if (std::isfinite(actual) && std::abs(actual - expected) <= tolerance)
        return;
    ++failures;
    std::cerr << "session-test.cpp:" << line << ": " << label << " actual=" << actual
              << " expected=" << expected << " tolerance=" << tolerance << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)
#define EXPECT_NEAR(actual, expected, tolerance) \
    expectNear((actual), (expected), (tolerance), #actual, __LINE__)

std::string makeConfig(bool slowdown, bool complementaryDisplay, int previewCount)
{
    std::string bytes;
    bytes += "frame_handling = \"";
    bytes += slowdown ? "slowdown" : "drop";
    bytes += "\"\n";
    bytes += "preview_count = " + std::to_string(previewCount) + "\n";
    bytes += "resolution = 2\n";
    bytes += "alternating_existence = true\n";
    bytes += "visible_phase_duration = 1\n";
    bytes += "imperceptible_phase_duration = 1\n";
    bytes += "complementary_display = ";
    bytes += complementaryDisplay ? "true" : "false";
    bytes += "\n";
    return bytes;
}

RunPhase toPhase(fixtures::FixtureRunPhase phase)
{
    switch (phase) {
    case fixtures::FixtureRunPhase::Stopped:
        return RunPhase::Stopped;
    case fixtures::FixtureRunPhase::Running:
        return RunPhase::Running;
    case fixtures::FixtureRunPhase::Paused:
        return RunPhase::Paused;
    case fixtures::FixtureRunPhase::Held:
        return RunPhase::Held;
    }
    return RunPhase::Stopped;
}

SourceRole toSourceRole(fixtures::FixtureSourceRole role)
{
    return role == fixtures::FixtureSourceRole::Chosen ? SourceRole::Chosen
                                                        : SourceRole::Paired;
}

ShellRole toShellRole(fixtures::FixtureShellRole role)
{
    switch (role) {
    case fixtures::FixtureShellRole::Chosen:
        return ShellRole::Chosen;
    case fixtures::FixtureShellRole::Paired:
        return ShellRole::Paired;
    case fixtures::FixtureShellRole::Hidden:
        return ShellRole::Hidden;
    }
    return ShellRole::Hidden;
}

SessionOutcome toOutcome(fixtures::FixtureOutcome outcome)
{
    switch (outcome) {
    case fixtures::FixtureOutcome::Applied:
        return SessionOutcome::Applied;
    case fixtures::FixtureOutcome::Unchanged:
        return SessionOutcome::Unchanged;
    case fixtures::FixtureOutcome::Rejected:
        return SessionOutcome::Rejected;
    }
    return SessionOutcome::Rejected;
}

// Independent source oracle: walk one-second impulse intervals instead of
// repeating the production floor formula.
SourceRole oracleSourceRole(std::int64_t frame, bool alternating)
{
    if (!alternating)
        return SourceRole::Chosen;
    const std::int64_t bounded = std::clamp<std::int64_t>(frame, 0, 600);
    for (std::int64_t impulse = 0; impulse <= 600 / 60; ++impulse) {
        const std::int64_t start = impulse * 60;
        const std::int64_t end = start + 60;
        if (bounded >= start && bounded < end)
            return impulse % 2 == 0 ? SourceRole::Chosen : SourceRole::Paired;
    }
    return SourceRole::Chosen;
}

// Independent shell oracle: walk complete resolution sample groups to locate
// the containing impulse instead of repeating production division/remainder.
ShellRole oracleShellRole(const WaveGeometry &wave, bool alternating, bool complementary)
{
    if (!alternating)
        return ShellRole::Chosen;
    const int level = wave.resolution >= 1 ? wave.resolution : 1;
    std::int64_t groupStart = 0;
    std::int64_t impulse = 0;
    while (wave.emission - groupStart >= level) {
        groupStart += level;
        ++impulse;
    }
    const bool evenImpulse = impulse % 2 == 0;
    if (complementary)
        return evenImpulse ? ShellRole::Chosen : ShellRole::Paired;
    const bool sharedBoundary = wave.emission == groupStart;
    return (evenImpulse || sharedBoundary) ? ShellRole::Chosen : ShellRole::Hidden;
}

bool sameSnapshot(const Snapshot &left, const Snapshot &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame ||
        left.av != right.av || left.resolution != right.resolution ||
        left.alternating != right.alternating ||
        left.sourcePhase != right.sourcePhase || left.sourceX != right.sourceX ||
        left.waves.size() != right.waves.size())
        return false;
    for (std::size_t i = 0; i < left.waves.size(); ++i) {
        const WaveGeometry &a = left.waves[i];
        const WaveGeometry &b = right.waves[i];
        if (a.emission != b.emission || a.centerX != b.centerX ||
            a.radius != b.radius || a.resolution != b.resolution ||
            a.emissionTime != b.emissionTime)
            return false;
    }
    return true;
}

bool sameView(const FrameView &left, const FrameView &right)
{
    if (!sameSnapshot(left.snapshot, right.snapshot))
        return false;
    if (left.roles.source != right.roles.source ||
        left.roles.shells != right.roles.shells)
        return false;
    if (left.orientation.w != right.orientation.w ||
        left.orientation.x != right.orientation.x ||
        left.orientation.y != right.orientation.y ||
        left.orientation.z != right.orientation.z ||
        left.log2Zoom != right.log2Zoom ||
        left.previewCount != right.previewCount ||
        left.complementaryDisplay != right.complementaryDisplay)
        return false;
    return true;
}

bool identityOrientation(const chaos::interaction::Quaternion &q)
{
    return q.w == 1.0 && q.x == 0.0 && q.y == 0.0 && q.z == 0.0;
}

void expectCoherentView(const FrameView &view, int line)
{
    expect(view.roles.source ==
               oracleSourceRole(view.snapshot.frame, view.snapshot.alternating),
           "view source role matches independent oracle", line);
    expect(view.roles.shells.size() == view.snapshot.waves.size(),
           "one shell role per snapshot wave", line);
    const std::size_t count =
        std::min(view.roles.shells.size(), view.snapshot.waves.size());
    for (std::size_t i = 0; i < count; ++i) {
        expect(view.roles.shells[i] ==
                   oracleShellRole(view.snapshot.waves[i], view.snapshot.alternating,
                                   view.complementaryDisplay),
               "view shell role matches independent oracle", line);
    }
    const double length =
        std::sqrt(view.orientation.w * view.orientation.w +
                  view.orientation.x * view.orientation.x +
                  view.orientation.y * view.orientation.y +
                  view.orientation.z * view.orientation.z);
    expectNear(length, 1.0, 1e-12, "unit orientation", line);
    expect(std::isfinite(view.log2Zoom), "finite log2Zoom", line);
}

void expectFixtureState(const FrameView &view,
                        const fixtures::SnapshotExpectation &expected, int line)
{
    const auto &snapshot = view.snapshot;
    expect(snapshot.runId == expected.runId, "fixture runId", line);
    expect(snapshot.revision == expected.revision, "fixture revision", line);
    expect(snapshot.phase == toPhase(expected.phase), "fixture phase", line);
    expect(snapshot.frame == expected.frame, "fixture frame", line);
    expect(snapshot.av == expected.av, "fixture av", line);
    expect(snapshot.resolution == expected.resolution, "fixture resolution", line);
    expect(snapshot.alternating == expected.alternating, "fixture alternating", line);
    expect(snapshot.sourcePhase ==
               (expected.sourcePhase == fixtures::FixtureSourcePhase::Visible
                    ? SourcePhase::Visible
                    : SourcePhase::Complementary),
           "fixture source phase", line);
    expectNear(snapshot.sourceX, expected.sourceX, 1e-12, "fixture sourceX", line);
    expect(snapshot.waves.size() == expected.waveCount, "fixture wave count", line);
}

std::size_t countChosen(const FrameView &view)
{
    return static_cast<std::size_t>(
        std::count(view.roles.shells.begin(), view.roles.shells.end(), ShellRole::Chosen));
}

std::size_t countPaired(const FrameView &view)
{
    return static_cast<std::size_t>(
        std::count(view.roles.shells.begin(), view.roles.shells.end(), ShellRole::Paired));
}

std::size_t countHidden(const FrameView &view)
{
    return static_cast<std::size_t>(
        std::count(view.roles.shells.begin(), view.roles.shells.end(), ShellRole::Hidden));
}

void expectRoleCounts(const FrameView &view, const fixtures::RoleCount &expected, int line)
{
    expect(countChosen(view) == expected.chosen, "chosen role count", line);
    expect(countPaired(view) == expected.paired, "paired role count", line);
    expect(countHidden(view) == expected.hidden, "hidden role count", line);
}

void expectReferenceStep(const FrameView &view, const fixtures::ReferenceStep &step,
                         bool complementaryDisplay, int line)
{
    expectFixtureState(view, step.state, line);
    expect(view.roles.source == toSourceRole(step.sourceRole),
           "fixture source role", line);
    expectRoleCounts(view,
                     complementaryDisplay ? step.displayOn : step.displayOff, line);
    expect(view.complementaryDisplay == complementaryDisplay,
           "fixture complementary display", line);
    expectCoherentView(view, line);
}

bool isEmptyEffects(const SessionEffects &effects)
{
    return !effects.requestRepaint && !effects.runStarted && !effects.phaseChanged &&
           !effects.sourcePopupRequested && !effects.resolutionPopupRequested &&
           effects.timer == TimerAction::None && effects.deadline == Clock::zero() &&
           !effects.wakeToken && !effects.paintToken;
}

void expectEmptyEffects(const SessionEffects &effects, int line)
{
    expect(isEmptyEffects(effects), "effects are empty", line);
}

struct FakeTimer
{
    bool armed = false;
    Clock deadline{0};
    std::optional<CallbackToken> token;
    int armCount = 0;
    int cancelCount = 0;
    int armWhileArmed = 0;

    void apply(const SessionEffects &effects)
    {
        switch (effects.timer) {
        case TimerAction::None:
            break;
        case TimerAction::Arm:
            if (armed) {
                ++armWhileArmed;
                expect(false, "timer armed while already armed", __LINE__);
            }
            armed = true;
            deadline = effects.deadline;
            token = effects.wakeToken;
            ++armCount;
            break;
        case TimerAction::Cancel:
            armed = false;
            token.reset();
            ++cancelCount;
            break;
        }
    }
};

SessionDispatchResult dispatch(Session &session, FakeTimer &timer,
                               const SessionInput &input, Clock now)
{
    const SessionDispatchResult result = session.dispatch(input, now);
    timer.apply(result.effects);
    return result;
}

SessionEffects fireWake(Session &session, FakeTimer &timer, Clock now)
{
    EXPECT(timer.armed);
    EXPECT(timer.token.has_value());
    if (!timer.armed || !timer.token)
        return SessionEffects{};
    const CallbackToken token = *timer.token;
    timer.armed = false;
    timer.token.reset();
    const SessionEffects effects = session.wake(token, now);
    timer.apply(effects);
    return effects;
}

SessionEffects deliverWake(Session &session, FakeTimer &timer,
                           const CallbackToken &token, Clock now)
{
    const SessionEffects effects = session.wake(token, now);
    timer.apply(effects);
    return effects;
}

SessionEffects deliverPainted(Session &session, FakeTimer &timer,
                              const CallbackToken &token, Clock now)
{
    const SessionEffects effects = session.painted(token, now);
    timer.apply(effects);
    return effects;
}

const fixtures::ScheduleCase *caseByLabel(std::string_view label)
{
    for (const auto &scheduleCase : fixtures::scheduleCases) {
        if (scheduleCase.label == label)
            return &scheduleCase;
    }
    return nullptr;
}

Clock deadlineForSlot(std::int64_t slot)
{
    for (const auto &deadline : fixtures::scheduleDeadlines) {
        if (deadline.slot == slot)
            return Clock{deadline.deadlineNanoseconds};
    }
    expect(false, "fixture scheduleDeadlines is missing the requested slot", __LINE__);
    return Clock{0};
}

Clock independentSlotDeadline(std::int64_t slot)
{
    return Clock{(slot * 1'000'000'000LL + 59) / 60};
}

void expectDiagnostic(const std::vector<StartupDiagnostic> &diagnostics,
                      const char *field, const char *code, int line)
{
    const bool found = std::any_of(
        diagnostics.begin(), diagnostics.end(), [&](const StartupDiagnostic &entry) {
            return entry.field == field && entry.code == code;
        });
    expect(found, "expected startup diagnostic present", line);
}

fixtures::SnapshotExpectation sessionInitialExpectation()
{
    fixtures::SnapshotExpectation expected = fixtures::referenceInitial;
    expected.av = 0.0; // Session::open creates the simulation with initial AV 0.
    return expected;
}

void checkOpenDiagnosticsAndInitialView()
{
    auto drop = Session::open(makeConfig(false, false, 4));
    EXPECT(drop.session.has_value());
    EXPECT(drop.diagnostics.empty());
    EXPECT(drop.settings.frameHandling == FrameHandling::Drop);
    EXPECT(drop.settings.display.previewCount == 4);
    EXPECT(!drop.settings.display.complementaryDisplay);
    EXPECT(drop.settings.simulation.resolution == fixtures::referenceResolution);
    EXPECT(drop.settings.simulation.alternatingExistence == fixtures::referenceAlternating);
    if (drop.session) {
        const FrameView view = drop.session->view();
        expectFixtureState(view, sessionInitialExpectation(), __LINE__);
        EXPECT(view.roles.source == SourceRole::Chosen);
        EXPECT(view.roles.shells.empty());
        EXPECT(identityOrientation(view.orientation));
        EXPECT(view.log2Zoom == 0.0);
        EXPECT(view.previewCount == 4);
        EXPECT(!view.complementaryDisplay);
        expectCoherentView(view, __LINE__);
    }

    auto slow = Session::open(makeConfig(true, true, 3));
    EXPECT(slow.session.has_value());
    EXPECT(slow.diagnostics.empty());
    EXPECT(slow.settings.frameHandling == FrameHandling::Slowdown);
    EXPECT(slow.settings.display.previewCount == 3);
    EXPECT(slow.settings.display.complementaryDisplay);
    if (slow.session) {
        const FrameView view = slow.session->view();
        expectFixtureState(view, sessionInitialExpectation(), __LINE__);
        EXPECT(view.previewCount == 3);
        EXPECT(view.complementaryDisplay);
        expectCoherentView(view, __LINE__);
    }

    auto readError = Session::open("resolution = 2\npreview_count = 3\n", true);
    EXPECT(readError.session.has_value());
    EXPECT(readError.diagnostics.size() == 1);
    if (readError.diagnostics.size() == 1) {
        EXPECT(readError.diagnostics[0].field == "startup");
        EXPECT(readError.diagnostics[0].code == "read-error");
    }
    EXPECT(readError.settings.frameHandling == FrameHandling::Drop);
    EXPECT(readError.settings.display.previewCount == 4);
    EXPECT(readError.settings.simulation.resolution == 1);
    EXPECT(!readError.settings.simulation.alternatingExistence);
    EXPECT(!readError.settings.display.complementaryDisplay);
    if (readError.session) {
        const FrameView view = readError.session->view();
        const fixtures::SnapshotExpectation fallback{
            0, 0, fixtures::FixtureRunPhase::Stopped, 0, 0.0, 1, false,
            fixtures::FixtureSourcePhase::Visible, 0.0, 0};
        expectFixtureState(view, fallback, __LINE__);
        EXPECT(view.previewCount == 4);
        EXPECT(!view.complementaryDisplay);
        expectCoherentView(view, __LINE__);
    }

    const std::string invalid =
        "frame_handling = \"bogus\"\n"
        "preview_count = 2\n"
        "preview_count = 3\n"
        "resolution = 3\n"
        "alternating_existence = true\n"
        "visible_phase_duration = 1\n"
        "imperceptible_phase_duration = 1\n"
        "complementary_display = true\n";
    auto bad = Session::open(invalid);
    EXPECT(bad.session.has_value());
    EXPECT(bad.diagnostics.size() == 3);
    expectDiagnostic(bad.diagnostics, "frame_handling", "invalid-value", __LINE__);
    expectDiagnostic(bad.diagnostics, "preview_count", "duplicate-key", __LINE__);
    expectDiagnostic(bad.diagnostics, "resolution", "invalid-value", __LINE__);
    EXPECT(bad.settings.frameHandling == FrameHandling::Drop);
    EXPECT(bad.settings.display.previewCount == 4);
    EXPECT(bad.settings.simulation.resolution == 1);
    EXPECT(bad.settings.simulation.alternatingExistence);
    EXPECT(bad.settings.display.complementaryDisplay);
    if (bad.session) {
        const FrameView view = bad.session->view();
        expectCoherentView(view, __LINE__);
        EXPECT(view.snapshot.phase == RunPhase::Stopped);
        EXPECT(view.snapshot.frame == 0);
        EXPECT(view.snapshot.revision == 0);
        EXPECT(view.snapshot.runId == 0);
        EXPECT(view.snapshot.resolution == 1);
        EXPECT(view.snapshot.alternating);
        EXPECT(view.previewCount == 4);
        EXPECT(view.complementaryDisplay);
    }
}

void checkDispatchOrderCoherenceAndValidation()
{
    auto opened = Session::open(makeConfig(false, false, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    const FrameView initial = session.view();

    for (const double value : fixtures::invalidAvValues) {
        const SessionDispatchResult rejected =
            dispatch(session, timer, SessionInput::setAv(value), Clock{0});
        EXPECT(rejected.outcome == SessionOutcome::Rejected);
        EXPECT(rejected.reason == std::string(fixtures::invalidAvCode));
        EXPECT(rejected.revision == fixtures::referenceInitial.revision);
        expectEmptyEffects(rejected.effects, __LINE__);
        EXPECT(sameView(session.view(), initial));
        EXPECT(!timer.armed);
    }

    for (const int level : fixtures::invalidCommandResolutionValues) {
        const SessionDispatchResult rejected =
            dispatch(session, timer, SessionInput::setResolution(level), Clock{0});
        EXPECT(rejected.outcome == SessionOutcome::Rejected);
        EXPECT(rejected.reason == std::string(fixtures::invalidResolutionCode));
        EXPECT(rejected.revision == fixtures::referenceInitial.revision);
        expectEmptyEffects(rejected.effects, __LINE__);
        EXPECT(sameView(session.view(), initial));
    }

    const SessionDispatchResult unchangedAv =
        dispatch(session, timer, SessionInput::setAv(0.0), Clock{0});
    EXPECT(unchangedAv.outcome == SessionOutcome::Unchanged);
    EXPECT(unchangedAv.reason.empty());
    EXPECT(unchangedAv.revision == 0);
    expectEmptyEffects(unchangedAv.effects, __LINE__);

    const SessionDispatchResult unchangedResolution =
        dispatch(session, timer, SessionInput::setResolution(2), Clock{0});
    EXPECT(unchangedResolution.outcome == SessionOutcome::Unchanged);
    EXPECT(unchangedResolution.reason.empty());
    EXPECT(unchangedResolution.revision == 0);
    expectEmptyEffects(unchangedResolution.effects, __LINE__);

    const SessionInput rightPress = SessionInput::pointerInput(
        PointerInput{PointerAction::Press, PointerButton::Right, PointerButton::Right,
                     100.0, 100.0, HitTarget::Scene, 10.0});
    const SessionDispatchResult popup =
        dispatch(session, timer, rightPress, Clock{0});
    EXPECT(popup.outcome == SessionOutcome::Applied);
    EXPECT(popup.revision == 0);
    EXPECT(popup.effects.resolutionPopupRequested);
    EXPECT(!popup.effects.requestRepaint);
    EXPECT(popup.effects.timer == TimerAction::None);
    EXPECT(!popup.effects.wakeToken && !popup.effects.paintToken);
    EXPECT(sameView(session.view(), initial));

    const SessionDispatchResult sourcePress = dispatch(
        session, timer,
        SessionInput::pointerInput(PointerInput{PointerAction::Press, PointerButton::Left,
                                                PointerButton::Left, 480.0, 320.0,
                                                HitTarget::Source, 10.0}),
        Clock{0});
    EXPECT(sourcePress.outcome == SessionOutcome::Unchanged);
    expectEmptyEffects(sourcePress.effects, __LINE__);
    const SessionDispatchResult sourceRelease = dispatch(
        session, timer,
        SessionInput::pointerInput(PointerInput{PointerAction::Release, PointerButton::Left,
                                                PointerButton::None, 480.0, 320.0,
                                                HitTarget::Source, 10.0}),
        Clock{0});
    EXPECT(sourceRelease.outcome == SessionOutcome::Applied);
    EXPECT(sourceRelease.revision == 0);
    EXPECT(sourceRelease.effects.sourcePopupRequested);
    EXPECT(!sourceRelease.effects.resolutionPopupRequested);
    EXPECT(!sourceRelease.effects.requestRepaint);
    EXPECT(sourceRelease.effects.timer == TimerAction::None);
    EXPECT(sameView(session.view(), initial));

    const SessionDispatchResult start =
        dispatch(session, timer, SessionInput::toggle(), Clock{0});
    EXPECT(start.outcome == SessionOutcome::Applied);
    EXPECT(start.revision == fixtures::referenceTrace[0].state.revision);
    EXPECT(start.reason.empty());
    EXPECT(start.effects.runStarted);
    EXPECT(start.effects.phaseChanged);
    EXPECT(start.effects.requestRepaint);
    EXPECT(start.effects.timer == TimerAction::Arm);
    EXPECT(start.effects.deadline == deadlineForSlot(1));
    EXPECT(start.effects.wakeToken.has_value());
    EXPECT(!start.effects.paintToken);
    if (start.effects.wakeToken) {
        EXPECT(start.effects.wakeToken->kind == CallbackToken::Kind::Wake);
        EXPECT(start.effects.wakeToken->runId == 1);
        EXPECT(start.effects.wakeToken->frame == 0);
        EXPECT(start.effects.wakeToken->generation != 0);
    }
    EXPECT(timer.armed);
    EXPECT(timer.deadline == deadlineForSlot(1));
    fixtures::ReferenceStep startExpectation = fixtures::referenceTrace[0];
    startExpectation.state.av = 0.0;
    expectReferenceStep(session.view(), startExpectation, false, __LINE__);

    const int armsAfterStart = timer.armCount;
    const SessionDispatchResult avEdit =
        dispatch(session, timer, SessionInput::setAv(fixtures::referenceAv), Clock{0});
    EXPECT(avEdit.outcome == SessionOutcome::Applied);
    EXPECT(avEdit.revision == 2);
    EXPECT(avEdit.effects.requestRepaint);
    EXPECT(avEdit.effects.timer == TimerAction::None);
    EXPECT(!avEdit.effects.runStarted && !avEdit.effects.phaseChanged);
    EXPECT(!avEdit.effects.wakeToken && !avEdit.effects.paintToken);
    EXPECT(timer.armCount == armsAfterStart);
    EXPECT(timer.armed);
    expectCoherentView(session.view(), __LINE__);
    EXPECT(session.view().snapshot.av == fixtures::referenceAv);
    EXPECT(session.view().snapshot.revision == 2);

    const SessionDispatchResult avRepeat =
        dispatch(session, timer, SessionInput::setAv(fixtures::referenceAv), Clock{0});
    EXPECT(avRepeat.outcome == SessionOutcome::Unchanged);
    EXPECT(avRepeat.revision == 2);
    expectEmptyEffects(avRepeat.effects, __LINE__);
    EXPECT(timer.armCount == armsAfterStart);

    const SessionDispatchResult resolutionEdit =
        dispatch(session, timer, SessionInput::setResolution(5), Clock{0});
    EXPECT(resolutionEdit.outcome == SessionOutcome::Applied);
    EXPECT(resolutionEdit.revision == 3);
    EXPECT(resolutionEdit.effects.requestRepaint);
    EXPECT(resolutionEdit.effects.timer == TimerAction::None);
    EXPECT(session.view().snapshot.resolution == 5);
    expectCoherentView(session.view(), __LINE__);

    const FrameView runningBeforeValidation = session.view();
    const std::optional<CallbackToken> runningTokenBefore = timer.token;
    const Clock runningDeadlineBefore = timer.deadline;
    const int runningArmCountBefore = timer.armCount;
    const SessionDispatchResult runningRejectedAv = dispatch(
        session, timer, SessionInput::setAv(std::numeric_limits<double>::quiet_NaN()),
        Clock{0});
    EXPECT(runningRejectedAv.outcome == SessionOutcome::Rejected);
    EXPECT(runningRejectedAv.reason == std::string(fixtures::invalidAvCode));
    EXPECT(runningRejectedAv.revision == 3);
    expectEmptyEffects(runningRejectedAv.effects, __LINE__);
    EXPECT(sameView(session.view(), runningBeforeValidation));
    EXPECT(timer.armed);
    EXPECT(timer.token == runningTokenBefore);
    EXPECT(timer.deadline == runningDeadlineBefore);
    EXPECT(timer.armCount == runningArmCountBefore);

    const SessionDispatchResult runningUnchangedAv = dispatch(
        session, timer, SessionInput::setAv(fixtures::referenceAv), Clock{0});
    EXPECT(runningUnchangedAv.outcome == SessionOutcome::Unchanged);
    EXPECT(runningUnchangedAv.reason.empty());
    EXPECT(runningUnchangedAv.revision == 3);
    expectEmptyEffects(runningUnchangedAv.effects, __LINE__);
    EXPECT(sameView(session.view(), runningBeforeValidation));
    EXPECT(timer.armed);
    EXPECT(timer.token == runningTokenBefore);
    EXPECT(timer.deadline == runningDeadlineBefore);
    EXPECT(timer.armCount == runningArmCountBefore);

    const SessionDispatchResult runningRejectedResolution = dispatch(
        session, timer, SessionInput::setResolution(3), Clock{0});
    EXPECT(runningRejectedResolution.outcome == SessionOutcome::Rejected);
    EXPECT(runningRejectedResolution.reason ==
           std::string(fixtures::invalidResolutionCode));
    EXPECT(runningRejectedResolution.revision == 3);
    expectEmptyEffects(runningRejectedResolution.effects, __LINE__);
    EXPECT(sameView(session.view(), runningBeforeValidation));
    EXPECT(timer.armed);
    EXPECT(timer.token == runningTokenBefore);
    EXPECT(timer.deadline == runningDeadlineBefore);
    EXPECT(timer.armCount == runningArmCountBefore);

    const SessionDispatchResult runningUnchangedResolution = dispatch(
        session, timer, SessionInput::setResolution(5), Clock{0});
    EXPECT(runningUnchangedResolution.outcome == SessionOutcome::Unchanged);
    EXPECT(runningUnchangedResolution.reason.empty());
    EXPECT(runningUnchangedResolution.revision == 3);
    expectEmptyEffects(runningUnchangedResolution.effects, __LINE__);
    EXPECT(sameView(session.view(), runningBeforeValidation));
    EXPECT(timer.armed);
    EXPECT(timer.token == runningTokenBefore);
    EXPECT(timer.deadline == runningDeadlineBefore);
    EXPECT(timer.armCount == runningArmCountBefore);

    const SessionDispatchResult pause =
        dispatch(session, timer, SessionInput::toggle(), Clock{1'000'000});
    EXPECT(pause.outcome == SessionOutcome::Applied);
    EXPECT(pause.revision == 4);
    EXPECT(pause.effects.phaseChanged);
    EXPECT(!pause.effects.runStarted);
    EXPECT(pause.effects.requestRepaint);
    EXPECT(pause.effects.timer == TimerAction::Cancel);
    EXPECT(!pause.effects.wakeToken && !pause.effects.paintToken);
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.phase == RunPhase::Paused);
    EXPECT(session.view().snapshot.frame == 0);
    EXPECT(session.view().snapshot.revision == 4);
    expectCoherentView(session.view(), __LINE__);

    const SessionDispatchResult resume =
        dispatch(session, timer, SessionInput::toggle(), Clock{2'000'000});
    EXPECT(resume.outcome == SessionOutcome::Applied);
    EXPECT(resume.revision == 5);
    EXPECT(resume.effects.phaseChanged);
    EXPECT(!resume.effects.runStarted);
    EXPECT(resume.effects.requestRepaint);
    EXPECT(resume.effects.timer == TimerAction::Arm);
    EXPECT(resume.effects.deadline ==
           Clock{17'666'667}); // 2 ms now + (16,666,667 - 1 ms active elapsed)
    EXPECT(resume.effects.wakeToken.has_value());
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    EXPECT(session.view().snapshot.frame == 0);
    EXPECT(session.view().snapshot.runId == 1);

    const SessionDispatchResult stop =
        dispatch(session, timer, SessionInput::stop(), Clock{2'500'000});
    EXPECT(stop.outcome == SessionOutcome::Applied);
    EXPECT(stop.revision == 6);
    EXPECT(stop.effects.phaseChanged);
    EXPECT(!stop.effects.runStarted);
    EXPECT(stop.effects.requestRepaint);
    EXPECT(stop.effects.timer == TimerAction::Cancel);
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.phase == RunPhase::Stopped);
    EXPECT(session.view().snapshot.frame == 0);
    EXPECT(session.view().snapshot.av == fixtures::referenceAv);
    EXPECT(session.view().snapshot.resolution == 5);
    expectCoherentView(session.view(), __LINE__);

    const SessionDispatchResult stopAgain =
        dispatch(session, timer, SessionInput::stop(), Clock{2'500'000});
    EXPECT(stopAgain.outcome == SessionOutcome::Unchanged);
    EXPECT(stopAgain.revision == 6);
    expectEmptyEffects(stopAgain.effects, __LINE__);
    EXPECT(!timer.armed);

    const SessionDispatchResult newRun =
        dispatch(session, timer, SessionInput::toggle(), Clock{3'000'000});
    EXPECT(newRun.outcome == SessionOutcome::Applied);
    EXPECT(newRun.revision == 7);
    EXPECT(newRun.effects.runStarted);
    EXPECT(newRun.effects.phaseChanged);
    EXPECT(newRun.effects.requestRepaint);
    EXPECT(newRun.effects.timer == TimerAction::Arm);
    EXPECT(newRun.effects.deadline == Clock{19'666'667});
    EXPECT(newRun.effects.wakeToken.has_value());
    if (newRun.effects.wakeToken) {
        EXPECT(newRun.effects.wakeToken->runId == 2);
        EXPECT(newRun.effects.wakeToken->frame == 0);
    }
    EXPECT(session.view().snapshot.runId == 2);
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    EXPECT(session.view().snapshot.frame == 0);
    EXPECT(session.view().snapshot.revision == 7);
    EXPECT(timer.armWhileArmed == 0);
}

void checkDropDeadlinesEarlyWakeDelayedAndCap()
{
    const fixtures::ScheduleCase *early = caseByLabel("early-slot1-drop");
    const fixtures::ScheduleCase *due = caseByLabel("due-slot1-drop");
    const fixtures::ScheduleCase *due60 = caseByLabel("due-slot60-drop");
    const fixtures::ScheduleCase *overshoot = caseByLabel("overshoot-drop");
    const fixtures::ScheduleCase *huge = caseByLabel("huge-elapsed-drop");
    EXPECT(early != nullptr && due != nullptr && due60 != nullptr &&
           overshoot != nullptr && huge != nullptr);
    if (!early || !due || !due60 || !overshoot || !huge)
        return;

    auto opened = Session::open(makeConfig(false, false, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    EXPECT(dispatch(session, timer, SessionInput::toggle(), Clock{0}).outcome ==
           SessionOutcome::Applied);
    const CallbackToken firstToken = timer.token ? *timer.token : CallbackToken{};
    EXPECT(timer.armed);
    EXPECT(timer.deadline == Clock{early->expectedNextDeadlineNanoseconds});

    const SessionEffects earlyEffects =
        fireWake(session, timer, Clock{early->activeElapsedNanoseconds});
    EXPECT(!earlyEffects.requestRepaint);
    EXPECT(!earlyEffects.runStarted && !earlyEffects.phaseChanged);
    EXPECT(!earlyEffects.sourcePopupRequested &&
           !earlyEffects.resolutionPopupRequested);
    EXPECT(!earlyEffects.paintToken);
    EXPECT(earlyEffects.timer == TimerAction::Arm);
    EXPECT(earlyEffects.deadline ==
           Clock{early->expectedNextDeadlineNanoseconds});
    EXPECT(earlyEffects.wakeToken.has_value());
    EXPECT(!earlyEffects.wakeToken ||
           *earlyEffects.wakeToken != firstToken);
    EXPECT(session.view().snapshot.frame == early->authoritativeFrame);
    EXPECT(session.view().snapshot.revision == 1);
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    EXPECT(timer.armed);
    if (timer.token)
        EXPECT(*timer.token != firstToken);

    const FrameView beforeStale = session.view();
    const std::optional<CallbackToken> pendingBefore = timer.token;
    const Clock deadlineBefore = timer.deadline;
    const SessionEffects staleWake =
        deliverWake(session, timer, firstToken, Clock{early->activeElapsedNanoseconds});
    EXPECT(isEmptyEffects(staleWake));
    EXPECT(sameView(session.view(), beforeStale));
    EXPECT(timer.armed);
    EXPECT(timer.token == pendingBefore);
    EXPECT(timer.deadline == deadlineBefore);

    const SessionEffects dueEffects =
        fireWake(session, timer, Clock{due->activeElapsedNanoseconds});
    EXPECT(dueEffects.requestRepaint);
    EXPECT(!dueEffects.runStarted && !dueEffects.phaseChanged);
    EXPECT(dueEffects.timer == TimerAction::Arm);
    EXPECT(dueEffects.deadline == Clock{due->expectedNextDeadlineNanoseconds});
    EXPECT(dueEffects.wakeToken.has_value());
    EXPECT(!dueEffects.paintToken);
    EXPECT(session.view().snapshot.frame == 1);
    EXPECT(session.view().snapshot.revision == 2);
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    expectCoherentView(session.view(), __LINE__);
    EXPECT(timer.armed);

    auto backwardOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(backwardOpened.session.has_value());
    if (backwardOpened.session) {
        Session &backwardSession = *backwardOpened.session;
        FakeTimer backwardTimer;
        EXPECT(dispatch(backwardSession, backwardTimer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        const SessionEffects earlyTenMs =
            fireWake(backwardSession, backwardTimer, Clock{10'000'000});
        EXPECT(!earlyTenMs.requestRepaint);
        EXPECT(earlyTenMs.timer == TimerAction::Arm);
        EXPECT(earlyTenMs.deadline == deadlineForSlot(1));
        const SessionEffects backwardSample =
            fireWake(backwardSession, backwardTimer, Clock{1});
        EXPECT(!backwardSample.requestRepaint);
        EXPECT(backwardSample.timer == TimerAction::Arm);
        EXPECT(backwardSample.deadline == deadlineForSlot(1));
        EXPECT(backwardSession.view().snapshot.frame == 0);
        EXPECT(backwardSession.view().snapshot.revision == 1);
        EXPECT(backwardTimer.armed);
        EXPECT(backwardTimer.deadline == deadlineForSlot(1));
        const SessionEffects afterBackward =
            fireWake(backwardSession, backwardTimer, Clock{16'666'666});
        EXPECT(!afterBackward.requestRepaint);
        EXPECT(afterBackward.timer == TimerAction::Arm);
        EXPECT(afterBackward.deadline == deadlineForSlot(1));
        EXPECT(afterBackward.wakeToken.has_value());
        EXPECT(backwardSession.view().snapshot.frame == 0);
        EXPECT(backwardSession.view().snapshot.revision == 1);
        EXPECT(backwardSession.view().snapshot.phase == RunPhase::Running);
        EXPECT(backwardTimer.armed);
        EXPECT(backwardTimer.deadline == deadlineForSlot(1));
    }

    auto delayed = Session::open(makeConfig(false, false, 4));
    EXPECT(delayed.session.has_value());
    if (delayed.session) {
        Session &delayedSession = *delayed.session;
        FakeTimer delayedTimer;
        EXPECT(dispatch(delayedSession, delayedTimer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        const SessionEffects effects =
            fireWake(delayedSession, delayedTimer,
                     Clock{due60->activeElapsedNanoseconds});
        EXPECT(effects.requestRepaint);
        EXPECT(!effects.phaseChanged);
        EXPECT(effects.timer == TimerAction::Arm);
        EXPECT(effects.deadline == Clock{due60->expectedNextDeadlineNanoseconds});
        EXPECT(delayedSession.view().snapshot.frame == 60);
        EXPECT(delayedSession.view().snapshot.revision == 2);
        EXPECT(delayedSession.view().snapshot.sourcePhase ==
               SourcePhase::Complementary);
        EXPECT(delayedSession.view().roles.source == SourceRole::Paired);
        expectCoherentView(delayedSession.view(), __LINE__);
    }

    auto capped = Session::open(makeConfig(false, false, 4));
    EXPECT(capped.session.has_value());
    if (capped.session) {
        Session &cappedSession = *capped.session;
        FakeTimer cappedTimer;
        EXPECT(dispatch(cappedSession, cappedTimer, SessionInput::setAv(0.5), Clock{0}).outcome ==
               SessionOutcome::Applied);
        const SessionDispatchResult cappedStart =
            dispatch(cappedSession, cappedTimer, SessionInput::toggle(), Clock{0});
        EXPECT(cappedStart.outcome == SessionOutcome::Applied);
        const CallbackToken cappedWakeToken =
            cappedStart.effects.wakeToken ? *cappedStart.effects.wakeToken
                                          : CallbackToken{};
        const SessionEffects effects =
            fireWake(cappedSession, cappedTimer,
                     Clock{overshoot->activeElapsedNanoseconds});
        EXPECT(effects.requestRepaint);
        EXPECT(effects.phaseChanged);
        EXPECT(!effects.runStarted);
        EXPECT(effects.timer == TimerAction::Cancel);
        EXPECT(!effects.wakeToken && !effects.paintToken);
        EXPECT(!cappedTimer.armed);
        const FrameView view = cappedSession.view();
        EXPECT(view.snapshot.phase == RunPhase::Held);
        EXPECT(view.snapshot.frame == 600);
        EXPECT(view.snapshot.sourcePhase == SourcePhase::Visible);
        EXPECT(view.roles.source == SourceRole::Chosen);
        const auto &endpoint = fixtures::endpointCounts[1]; // N=2
        EXPECT(view.snapshot.waves.size() == endpoint.emitted);
        expectRoleCounts(view, endpoint.displayOff, __LINE__);
        expectCoherentView(view, __LINE__);
        const FrameView heldBefore = cappedSession.view();
        const SessionEffects staleAfterHeld =
            deliverWake(cappedSession, cappedTimer, cappedWakeToken,
                        Clock{overshoot->activeElapsedNanoseconds});
        EXPECT(isEmptyEffects(staleAfterHeld));
        EXPECT(sameView(cappedSession.view(), heldBefore));
        EXPECT(!cappedTimer.armed);
    }

    auto hugeSession = Session::open(makeConfig(false, false, 4));
    EXPECT(hugeSession.session.has_value());
    if (hugeSession.session) {
        Session &hs = *hugeSession.session;
        FakeTimer ht;
        EXPECT(dispatch(hs, ht, SessionInput::toggle(), Clock{0}).outcome ==
               SessionOutcome::Applied);
        const SessionEffects effects =
            fireWake(hs, ht, Clock{huge->activeElapsedNanoseconds});
        EXPECT(effects.requestRepaint);
        EXPECT(effects.phaseChanged);
        EXPECT(effects.timer == TimerAction::Cancel);
        EXPECT(!ht.armed);
        EXPECT(hs.view().snapshot.phase == RunPhase::Held);
        EXPECT(hs.view().snapshot.frame == 600);
        EXPECT(effects.deadline == Clock{0});
        expectCoherentView(hs.view(), __LINE__);
    }
}

void checkSlowdownPaintAndArming()
{
    auto opened = Session::open(makeConfig(true, false, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    EXPECT(!timer.armed);
    const fixtures::ScheduleCase *earlySlow = caseByLabel("early-slot1-slowdown");
    const fixtures::ScheduleCase *dueSlow = caseByLabel("due-slot1-slowdown");
    EXPECT(earlySlow != nullptr && dueSlow != nullptr);
    if (!earlySlow || !dueSlow)
        return;

    const SessionDispatchResult start =
        dispatch(session, timer, SessionInput::toggle(), Clock{0});
    EXPECT(start.outcome == SessionOutcome::Applied);
    EXPECT(start.revision == 1);
    EXPECT(start.effects.runStarted);
    EXPECT(start.effects.phaseChanged);
    EXPECT(start.effects.requestRepaint);
    EXPECT(start.effects.timer == TimerAction::None);
    EXPECT(!start.effects.wakeToken);
    EXPECT(start.effects.paintToken.has_value());
    EXPECT(!timer.armed);
    const CallbackToken paintToken =
        start.effects.paintToken ? *start.effects.paintToken : CallbackToken{};
    EXPECT(paintToken.kind == CallbackToken::Kind::Paint);
    EXPECT(paintToken.runId == 1);
    EXPECT(paintToken.frame == 0);
    EXPECT(paintToken.generation != 0);

    const FrameView pendingBefore = session.view();
    const SessionEffects wrongKindWake =
        deliverWake(session, timer, paintToken, Clock{0});
    EXPECT(isEmptyEffects(wrongKindWake));
    EXPECT(!timer.armed);
    EXPECT(sameView(session.view(), pendingBefore));
    const SessionEffects wrongGenerationPaint =
        deliverPainted(session, timer,
                       CallbackToken{paintToken.runId, paintToken.frame,
                                     paintToken.generation + 50, paintToken.kind},
                       Clock{0});
    EXPECT(isEmptyEffects(wrongGenerationPaint));
    const SessionEffects wrongFramePaint =
        deliverPainted(session, timer,
                       CallbackToken{paintToken.runId, paintToken.frame + 1,
                                     paintToken.generation, paintToken.kind},
                       Clock{0});
    EXPECT(isEmptyEffects(wrongFramePaint));
    const SessionEffects wrongRunPaint =
        deliverPainted(session, timer,
                       CallbackToken{paintToken.runId + 1, paintToken.frame,
                                     paintToken.generation, paintToken.kind},
                       Clock{0});
    EXPECT(isEmptyEffects(wrongRunPaint));
    const SessionEffects wrongKindPaint =
        deliverPainted(session, timer,
                       CallbackToken{paintToken.runId, paintToken.frame,
                                     paintToken.generation, CallbackToken::Kind::Wake},
                       Clock{0});
    EXPECT(isEmptyEffects(wrongKindPaint));
    EXPECT(sameView(session.view(), pendingBefore));
    EXPECT(!timer.armed);

    const SessionDispatchResult avEdit =
        dispatch(session, timer, SessionInput::setAv(fixtures::referenceAv),
                 Clock{1'000'000});
    EXPECT(avEdit.outcome == SessionOutcome::Applied);
    EXPECT(avEdit.revision == 2);
    EXPECT(avEdit.effects.requestRepaint);
    EXPECT(avEdit.effects.timer == TimerAction::None);
    EXPECT(avEdit.effects.paintToken == paintToken);
    const SessionDispatchResult resolutionEdit =
        dispatch(session, timer, SessionInput::setResolution(5), Clock{1'000'000});
    EXPECT(resolutionEdit.outcome == SessionOutcome::Applied);
    EXPECT(resolutionEdit.revision == 3);
    EXPECT(resolutionEdit.effects.requestRepaint);
    EXPECT(resolutionEdit.effects.timer == TimerAction::None);
    EXPECT(resolutionEdit.effects.paintToken == paintToken);
    const SessionDispatchResult orbitPress = dispatch(
        session, timer,
        SessionInput::pointerInput(PointerInput{PointerAction::Press,
                                                PointerButton::Left,
                                                PointerButton::Left, 10.0, 10.0,
                                                HitTarget::Scene, 10.0}),
        Clock{1'000'000});
    expectEmptyEffects(orbitPress.effects, __LINE__);
    const SessionDispatchResult orbitMove = dispatch(
        session, timer,
        SessionInput::pointerInput(PointerInput{PointerAction::Move,
                                                PointerButton::None,
                                                PointerButton::Left, 10.0, 190.0,
                                                HitTarget::Scene, 10.0}),
        Clock{1'000'000});
    EXPECT(orbitMove.outcome == SessionOutcome::Applied);
    EXPECT(orbitMove.effects.requestRepaint);
    EXPECT(orbitMove.effects.timer == TimerAction::None);
    EXPECT(orbitMove.effects.paintToken == paintToken);
    EXPECT(orbitMove.revision == 3);
    const SessionDispatchResult wheel = dispatch(
        session, timer, SessionInput::wheelInput(WheelInput{0.0, 120.0, 0.0, 0.0}),
        Clock{1'000'000});
    EXPECT(wheel.outcome == SessionOutcome::Applied);
    EXPECT(wheel.effects.requestRepaint);
    EXPECT(wheel.effects.timer == TimerAction::None);
    EXPECT(wheel.effects.paintToken == paintToken);
    EXPECT(wheel.revision == 3);
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.revision == 3);
    EXPECT(session.view().snapshot.av == fixtures::referenceAv);
    EXPECT(session.view().snapshot.resolution == 5);
    EXPECT_NEAR(session.view().log2Zoom, 0.125, 1e-12);
    expectCoherentView(session.view(), __LINE__);

    const SessionEffects armed =
        deliverPainted(session, timer, paintToken, Clock{2'000'000});
    EXPECT(!armed.requestRepaint && !armed.phaseChanged && !armed.runStarted);
    EXPECT(armed.timer == TimerAction::Arm);
    EXPECT(armed.deadline == deadlineForSlot(1)); // 2 ms + (16,666,667 - 2 ms)
    EXPECT(armed.wakeToken.has_value());
    EXPECT(!armed.paintToken);
    EXPECT(timer.armed);
    if (armed.wakeToken) {
        EXPECT(armed.wakeToken->kind == CallbackToken::Kind::Wake);
        EXPECT(armed.wakeToken->runId == 1);
        EXPECT(armed.wakeToken->frame == 0);
        EXPECT(armed.wakeToken->generation > paintToken.generation);
    }

    const FrameView armedView = session.view();
    const std::optional<CallbackToken> armedToken = timer.token;
    const SessionEffects repeatedPaint =
        deliverPainted(session, timer, paintToken, Clock{2'000'000});
    EXPECT(isEmptyEffects(repeatedPaint));
    EXPECT(sameView(session.view(), armedView));
    EXPECT(timer.armed);
    EXPECT(timer.token == armedToken);

    const SessionEffects paintTokenAsWake =
        deliverWake(session, timer, paintToken, Clock{2'000'000});
    EXPECT(isEmptyEffects(paintTokenAsWake));
    EXPECT(timer.armed);
    EXPECT(timer.token == armedToken);

    const SessionEffects early =
        fireWake(session, timer, Clock{earlySlow->activeElapsedNanoseconds});
    EXPECT(!early.requestRepaint && !early.phaseChanged && !early.runStarted);
    EXPECT(early.timer == TimerAction::Arm);
    EXPECT(early.deadline ==
           Clock{earlySlow->expectedNextDeadlineNanoseconds});
    EXPECT(early.wakeToken.has_value());
    EXPECT(timer.armed);
    EXPECT(session.view().snapshot.frame == 0);
    EXPECT(session.view().snapshot.revision == 3);
    if (armedToken && early.wakeToken)
        EXPECT(*early.wakeToken != *armedToken);

    const SessionEffects due =
        fireWake(session, timer, Clock{dueSlow->activeElapsedNanoseconds});
    EXPECT(due.requestRepaint);
    EXPECT(!due.phaseChanged && !due.runStarted);
    EXPECT(due.timer == TimerAction::None);
    EXPECT(due.paintToken.has_value());
    EXPECT(!due.wakeToken);
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.frame == 1);
    EXPECT(session.view().snapshot.revision == 4);
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    expectCoherentView(session.view(), __LINE__);
    const CallbackToken frameOnePaint =
        due.paintToken ? *due.paintToken : CallbackToken{};
    EXPECT(frameOnePaint.kind == CallbackToken::Kind::Paint);
    EXPECT(frameOnePaint.frame == 1);
    EXPECT(frameOnePaint.generation > paintToken.generation);

    const SessionEffects delayedArm =
        deliverPainted(session, timer, frameOnePaint, Clock{20'000'000});
    EXPECT(delayedArm.timer == TimerAction::Arm);
    EXPECT(delayedArm.deadline ==
           Clock{dueSlow->expectedNextDeadlineNanoseconds});
    EXPECT(delayedArm.wakeToken.has_value());
    EXPECT(timer.armed);

    auto zeroDelayOpened = Session::open(makeConfig(true, false, 4));
    EXPECT(zeroDelayOpened.session.has_value());
    if (zeroDelayOpened.session) {
        Session &zs = *zeroDelayOpened.session;
        FakeTimer zt;
        const SessionDispatchResult zstart =
            dispatch(zs, zt, SessionInput::toggle(), Clock{0});
        EXPECT(zstart.outcome == SessionOutcome::Applied);
        EXPECT(zstart.effects.paintToken.has_value());
        if (zstart.effects.paintToken) {
            const SessionEffects zarm0 =
                deliverPainted(zs, zt, *zstart.effects.paintToken, Clock{0});
            EXPECT(zarm0.timer == TimerAction::Arm);
            EXPECT(zarm0.deadline == deadlineForSlot(1));
            const SessionEffects zwake1 =
                fireWake(zs, zt, deadlineForSlot(1));
            EXPECT(zwake1.requestRepaint);
            EXPECT(zs.view().snapshot.frame == 1);
            EXPECT(zs.view().snapshot.revision == 2);
            EXPECT(zwake1.paintToken.has_value());
            if (zwake1.paintToken) {
                const SessionEffects zlateArm =
                    deliverPainted(zs, zt, *zwake1.paintToken, Clock{40'000'000});
                EXPECT(zlateArm.timer == TimerAction::Arm);
                EXPECT(zlateArm.deadline == Clock{40'000'000});
                EXPECT(zt.armed);
                EXPECT(zt.deadline == Clock{40'000'000});
                const SessionEffects znext =
                    fireWake(zs, zt, Clock{40'000'000});
                EXPECT(znext.requestRepaint);
                EXPECT(znext.timer == TimerAction::None);
                EXPECT(znext.paintToken.has_value());
                EXPECT(!zt.armed);
                EXPECT(zs.view().snapshot.frame == 2);
                EXPECT(zs.view().snapshot.revision == 3);
                EXPECT(zs.view().snapshot.phase == RunPhase::Running);
            }
        }
    }

    auto overshootOpened = Session::open(makeConfig(true, false, 4));
    EXPECT(overshootOpened.session.has_value());
    if (overshootOpened.session) {
        const fixtures::ScheduleCase *overshootSlow =
            caseByLabel("overshoot-slowdown");
        EXPECT(overshootSlow != nullptr);
        if (overshootSlow) {
            Session &os = *overshootOpened.session;
            FakeTimer ot;
            const auto startResult =
                dispatch(os, ot, SessionInput::toggle(), Clock{0});
            EXPECT(startResult.effects.paintToken.has_value());
            if (startResult.effects.paintToken) {
                const CallbackToken p0 = *startResult.effects.paintToken;
                const auto armed0 = deliverPainted(os, ot, p0, Clock{0});
                EXPECT(armed0.timer == TimerAction::Arm);
                const SessionEffects effects = fireWake(
                    os, ot, Clock{overshootSlow->activeElapsedNanoseconds});
                EXPECT(effects.requestRepaint);
                EXPECT(effects.timer == TimerAction::None);
                EXPECT(effects.paintToken.has_value());
                EXPECT(os.view().snapshot.frame == 1);
                EXPECT(os.view().snapshot.phase == RunPhase::Running);
                expectCoherentView(os.view(), __LINE__);
                if (effects.paintToken) {
                    const CallbackToken p1 = *effects.paintToken;
                    const SessionEffects arm = deliverPainted(
                        os, ot, p1,
                        Clock{overshootSlow->activeElapsedNanoseconds});
                    EXPECT(arm.timer == TimerAction::Arm);
                    EXPECT(arm.deadline ==
                           Clock{overshootSlow->expectedNextDeadlineNanoseconds});
                }
            }
        }
    }

    auto hugeOpened = Session::open(makeConfig(true, false, 4));
    EXPECT(hugeOpened.session.has_value());
    if (hugeOpened.session) {
        const fixtures::ScheduleCase *hugeSlow =
            caseByLabel("huge-elapsed-slowdown");
        EXPECT(hugeSlow != nullptr);
        if (hugeSlow) {
            Session &hs = *hugeOpened.session;
            FakeTimer ht;
            const auto startResult =
                dispatch(hs, ht, SessionInput::toggle(), Clock{100});
            EXPECT(startResult.effects.paintToken.has_value());
            if (startResult.effects.paintToken) {
                const CallbackToken p0 = *startResult.effects.paintToken;
                const SessionEffects armed0 =
                    deliverPainted(hs, ht, p0, Clock{100});
                EXPECT(armed0.timer == TimerAction::Arm);
                EXPECT(armed0.deadline == Clock{16'666'767});
                const SessionEffects dueEffects =
                    fireWake(hs, ht, Clock{hugeSlow->activeElapsedNanoseconds});
                EXPECT(dueEffects.requestRepaint);
                EXPECT(dueEffects.paintToken.has_value());
                EXPECT(hs.view().snapshot.frame == 1);
                EXPECT(hs.view().snapshot.phase == RunPhase::Running);
                if (dueEffects.paintToken) {
                    const CallbackToken p1 = *dueEffects.paintToken;
                    const SessionEffects arm = deliverPainted(
                        hs, ht, p1, Clock{hugeSlow->activeElapsedNanoseconds});
                    EXPECT(arm.timer == TimerAction::Arm);
                    EXPECT(arm.deadline ==
                           Clock{hugeSlow->expectedNextDeadlineNanoseconds});
                    EXPECT(arm.deadline == Clock::max());
                }
            }
        }
    }
}

void checkSlowdownFullRunAndResume()
{
    auto opened = Session::open(makeConfig(true, false, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    const SessionDispatchResult start =
        dispatch(session, timer, SessionInput::toggle(), Clock{0});
    EXPECT(start.outcome == SessionOutcome::Applied);
    EXPECT(start.effects.requestRepaint);
    EXPECT(start.effects.paintToken.has_value());
    EXPECT(!timer.armed);
    if (!start.effects.paintToken)
        return;
    const CallbackToken initialPaint = *start.effects.paintToken;
    EXPECT(initialPaint.kind == CallbackToken::Kind::Paint);
    EXPECT(initialPaint.frame == 0);

    const SessionEffects firstArm =
        deliverPainted(session, timer, initialPaint, Clock{0});
    EXPECT(firstArm.timer == TimerAction::Arm);
    EXPECT(firstArm.deadline == independentSlotDeadline(1));
    EXPECT(timer.deadline == independentSlotDeadline(1));

    std::optional<CallbackToken> lastPaintToken;
    for (std::int64_t frame = 1; frame <= 599; ++frame) {
        EXPECT(timer.armed);
        const Clock expectedDeadline = independentSlotDeadline(frame);
        EXPECT(timer.deadline == expectedDeadline);
        const SessionEffects wakeEffects =
            fireWake(session, timer, expectedDeadline);
        EXPECT(wakeEffects.requestRepaint);
        EXPECT(!wakeEffects.phaseChanged);
        EXPECT(wakeEffects.timer == TimerAction::None);
        EXPECT(wakeEffects.paintToken.has_value());
        EXPECT(!wakeEffects.wakeToken);
        EXPECT(!timer.armed);
        EXPECT(session.view().snapshot.frame == frame);
        EXPECT(session.view().snapshot.phase == RunPhase::Running);
        EXPECT(session.view().snapshot.revision ==
               static_cast<std::uint64_t>(frame + 1));
        if (!wakeEffects.paintToken)
            return;
        const CallbackToken paintToken = *wakeEffects.paintToken;
        EXPECT(paintToken.kind == CallbackToken::Kind::Paint);
        EXPECT(paintToken.frame == frame);
        EXPECT(paintToken.runId == 1);
        lastPaintToken = paintToken;
        const SessionEffects arm =
            deliverPainted(session, timer, paintToken, expectedDeadline);
        EXPECT(arm.timer == TimerAction::Arm);
        EXPECT(arm.deadline == independentSlotDeadline(frame + 1));
        EXPECT(!arm.requestRepaint);
        EXPECT(arm.wakeToken.has_value());
        if (frame == 1 || frame == 60 || frame == 600 - 1)
            expectCoherentView(session.view(), __LINE__);
    }

    EXPECT(timer.armed);
    EXPECT(timer.deadline == independentSlotDeadline(600));
    const std::optional<CallbackToken> preHeldWakeToken = timer.token;
    const SessionEffects held = fireWake(session, timer, Clock{10'000'000'000LL});
    EXPECT(held.requestRepaint);
    EXPECT(held.phaseChanged);
    EXPECT(!held.runStarted);
    EXPECT(held.timer == TimerAction::Cancel);
    EXPECT(!held.wakeToken && !held.paintToken);
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.phase == RunPhase::Held);
    EXPECT(session.view().snapshot.frame == 600);
    EXPECT(session.view().snapshot.revision == 601);
    expectRoleCounts(session.view(), fixtures::endpointCounts[1].displayOff, __LINE__);
    expectCoherentView(session.view(), __LINE__);

    const FrameView heldView = session.view();
    EXPECT(lastPaintToken.has_value());
    if (lastPaintToken) {
        const SessionEffects stalePaint =
            deliverPainted(session, timer, *lastPaintToken, Clock{10'000'000'000LL});
        EXPECT(isEmptyEffects(stalePaint));
        EXPECT(sameView(session.view(), heldView));
        EXPECT(!timer.armed);
    }
    if (preHeldWakeToken) {
        const SessionEffects staleWake =
            deliverWake(session, timer, *preHeldWakeToken, Clock{10'000'000'000LL});
        EXPECT(isEmptyEffects(staleWake));
        EXPECT(sameView(session.view(), heldView));
        EXPECT(!timer.armed);
    }

    const SessionDispatchResult restarted =
        dispatch(session, timer, SessionInput::toggle(), Clock{10'000'000'001LL});
    EXPECT(restarted.outcome == SessionOutcome::Applied);
    EXPECT(restarted.revision == 602);
    EXPECT(restarted.effects.runStarted);
    EXPECT(restarted.effects.phaseChanged);
    EXPECT(restarted.effects.requestRepaint);
    EXPECT(restarted.effects.timer == TimerAction::None);
    EXPECT(!restarted.effects.wakeToken);
    EXPECT(restarted.effects.paintToken.has_value());
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.runId == 2);
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    EXPECT(session.view().snapshot.frame == 0);
    if (restarted.effects.paintToken) {
        const CallbackToken freshPaint = *restarted.effects.paintToken;
        EXPECT(freshPaint.kind == CallbackToken::Kind::Paint);
        EXPECT(freshPaint.runId == 2);
        EXPECT(freshPaint.frame == 0);
        if (lastPaintToken)
            EXPECT(freshPaint != *lastPaintToken);
        const FrameView restartedView = session.view();
        if (lastPaintToken) {
            EXPECT(isEmptyEffects(deliverPainted(
                session, timer, *lastPaintToken, Clock{10'000'000'001LL})));
            EXPECT(sameView(session.view(), restartedView));
            EXPECT(!timer.armed);
        }
        if (preHeldWakeToken) {
            EXPECT(isEmptyEffects(deliverWake(
                session, timer, *preHeldWakeToken, Clock{10'000'000'001LL})));
            EXPECT(sameView(session.view(), restartedView));
            EXPECT(!timer.armed);
        }
        const SessionEffects freshArm = deliverPainted(
            session, timer, freshPaint, Clock{10'000'000'001LL});
        EXPECT(freshArm.timer == TimerAction::Arm);
        EXPECT(freshArm.deadline == Clock{10'016'666'668});
        EXPECT(freshArm.wakeToken.has_value());
        if (freshArm.wakeToken) {
            EXPECT(freshArm.wakeToken->runId == 2);
            EXPECT(freshArm.wakeToken->frame == 0);
        }
        EXPECT(timer.armed);
        EXPECT(timer.deadline == Clock{10'016'666'668});
        const SessionEffects firstRestartWake =
            fireWake(session, timer, Clock{10'016'666'668});
        EXPECT(firstRestartWake.requestRepaint);
        EXPECT(!firstRestartWake.phaseChanged && !firstRestartWake.runStarted);
        EXPECT(firstRestartWake.timer == TimerAction::None);
        EXPECT(firstRestartWake.paintToken.has_value());
        EXPECT(!timer.armed);
        EXPECT(session.view().snapshot.runId == 2);
        EXPECT(session.view().snapshot.frame == 1);
        EXPECT(session.view().snapshot.revision == 603);
        if (firstRestartWake.paintToken) {
            const SessionEffects nextRestartArm = deliverPainted(
                session, timer, *firstRestartWake.paintToken,
                Clock{10'016'666'668});
            EXPECT(nextRestartArm.timer == TimerAction::Arm);
            EXPECT(nextRestartArm.deadline == Clock{10'033'333'335});
            EXPECT(nextRestartArm.wakeToken.has_value());
            EXPECT(timer.armed);
            EXPECT(timer.deadline == Clock{10'033'333'335});
        }
    }

    auto resumedOpened = Session::open(makeConfig(true, false, 4));
    EXPECT(resumedOpened.session.has_value());
    if (!resumedOpened.session)
        return;
    Session &resumed = *resumedOpened.session;
    FakeTimer resumedTimer;
    const SessionDispatchResult resumedStart =
        dispatch(resumed, resumedTimer, SessionInput::toggle(), Clock{0});
    EXPECT(resumedStart.outcome == SessionOutcome::Applied);
    if (!resumedStart.effects.paintToken)
        return;
    const CallbackToken p0 = *resumedStart.effects.paintToken;
    const SessionEffects resumedArm0 =
        deliverPainted(resumed, resumedTimer, p0, Clock{0});
    EXPECT(resumedArm0.timer == TimerAction::Arm);
    EXPECT(resumedArm0.deadline == deadlineForSlot(1));
    const SessionEffects wakeOne =
        fireWake(resumed, resumedTimer, deadlineForSlot(1));
    EXPECT(resumed.view().snapshot.frame == 1);
    EXPECT(resumed.view().snapshot.revision == 2);
    if (!wakeOne.paintToken)
        return;
    const CallbackToken p1 = *wakeOne.paintToken;

    const SessionDispatchResult pause =
        dispatch(resumed, resumedTimer, SessionInput::toggle(), Clock{20'000'000});
    EXPECT(pause.outcome == SessionOutcome::Applied);
    EXPECT(pause.revision == 3);
    EXPECT(pause.effects.phaseChanged);
    EXPECT(pause.effects.requestRepaint);
    EXPECT(pause.effects.timer == TimerAction::Cancel);
    EXPECT(!pause.effects.paintToken && !pause.effects.wakeToken);
    EXPECT(!resumedTimer.armed);
    EXPECT(resumed.view().snapshot.phase == RunPhase::Paused);
    EXPECT(resumed.view().snapshot.frame == 1);
    const FrameView pausedView = resumed.view();

    const SessionEffects stalePaint =
        deliverPainted(resumed, resumedTimer, p1, Clock{20'000'000});
    EXPECT(isEmptyEffects(stalePaint));
    EXPECT(sameView(resumed.view(), pausedView));
    EXPECT(!resumedTimer.armed);

    const SessionDispatchResult resume =
        dispatch(resumed, resumedTimer, SessionInput::toggle(), Clock{1'000'000'000});
    EXPECT(resume.outcome == SessionOutcome::Applied);
    EXPECT(resume.revision == 4);
    EXPECT(resume.effects.phaseChanged);
    EXPECT(resume.effects.requestRepaint);
    EXPECT(resume.effects.timer == TimerAction::None);
    EXPECT(resume.effects.paintToken.has_value());
    EXPECT(!resume.effects.wakeToken);
    EXPECT(!resumedTimer.armed);
    EXPECT(resumed.view().snapshot.phase == RunPhase::Running);
    EXPECT(resumed.view().snapshot.frame == 1);
    if (!resume.effects.paintToken)
        return;
    const CallbackToken p2 = *resume.effects.paintToken;
    const SessionEffects arm2 =
        deliverPainted(resumed, resumedTimer, p2, Clock{1'000'000'000});
    EXPECT(arm2.timer == TimerAction::Arm);
    EXPECT(arm2.deadline == Clock{1'013'333'334});
    const SessionEffects wakeTwo =
        fireWake(resumed, resumedTimer, Clock{1'013'333'334});
    EXPECT(wakeTwo.requestRepaint);
    EXPECT(wakeTwo.paintToken.has_value());
    EXPECT(resumed.view().snapshot.frame == 2);
    EXPECT(resumed.view().snapshot.revision == 5);
    EXPECT(resumed.view().snapshot.phase == RunPhase::Running);
}

void checkPauseResumeFractionalSlot()
{
    auto opened = Session::open(makeConfig(false, false, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    const SessionDispatchResult start =
        dispatch(session, timer, SessionInput::toggle(), Clock{0});
    EXPECT(start.outcome == SessionOutcome::Applied);
    EXPECT(timer.armed);
    EXPECT(timer.deadline == deadlineForSlot(1));

    const SessionEffects fractional =
        fireWake(session, timer, Clock{fixtures::fractionalSlotElapsedNanoseconds});
    EXPECT(fractional.requestRepaint);
    EXPECT(fractional.timer == TimerAction::Arm);
    EXPECT(fractional.deadline ==
           Clock{fixtures::fractionalSlotNextDeadlineNanoseconds});
    EXPECT(session.view().snapshot.frame == 45);
    EXPECT(session.view().snapshot.revision == 2);
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    const CallbackToken prePauseToken =
        timer.token ? *timer.token : CallbackToken{};
    expectCoherentView(session.view(), __LINE__);

    const SessionDispatchResult pause =
        dispatch(session, timer, SessionInput::toggle(), Clock{760'000'000});
    EXPECT(pause.outcome == SessionOutcome::Applied);
    EXPECT(pause.revision == 3);
    EXPECT(pause.effects.phaseChanged);
    EXPECT(pause.effects.requestRepaint);
    EXPECT(pause.effects.timer == TimerAction::Cancel);
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.phase == RunPhase::Paused);
    EXPECT(session.view().snapshot.frame == 45);

    const FrameView pausedView = session.view();
    const SessionEffects staleWake =
        deliverWake(session, timer, prePauseToken, Clock{766'666'667});
    EXPECT(isEmptyEffects(staleWake));
    EXPECT(sameView(session.view(), pausedView));
    EXPECT(!timer.armed);

    const SessionDispatchResult resume =
        dispatch(session, timer, SessionInput::toggle(), Clock{5'000'000'000});
    EXPECT(resume.outcome == SessionOutcome::Applied);
    EXPECT(resume.revision == 4);
    EXPECT(resume.effects.phaseChanged);
    EXPECT(resume.effects.requestRepaint);
    EXPECT(resume.effects.timer == TimerAction::Arm);
    EXPECT(resume.effects.deadline == Clock{5'006'666'667});
    EXPECT(resume.effects.wakeToken.has_value());
    EXPECT(!resume.effects.paintToken);
    EXPECT(timer.armed);
    EXPECT(timer.deadline == Clock{5'006'666'667});

    const SessionEffects nextWake = fireWake(session, timer, Clock{5'006'666'667});
    EXPECT(nextWake.requestRepaint);
    EXPECT(nextWake.timer == TimerAction::Arm);
    EXPECT(nextWake.deadline == Clock{5'023'333'334});
    EXPECT(session.view().snapshot.frame == 46);
    EXPECT(session.view().snapshot.revision == 5);
    EXPECT(session.view().snapshot.phase == RunPhase::Running);
    expectCoherentView(session.view(), __LINE__);
}

void runReferenceTrace(bool complementaryDisplay)
{
    auto opened = Session::open(makeConfig(false, complementaryDisplay, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    Clock now{0};

    // The S4 reference trace starts from AV 0.5; Session::open starts at AV 0
    // and reaches 0.5 through one explicit SetAv, so revisions shift by one.
    const std::uint64_t traceRevisionOffset = 1;
    const FrameView initial = session.view();
    expectFixtureState(initial, sessionInitialExpectation(), __LINE__);
    EXPECT(initial.complementaryDisplay == complementaryDisplay);
    EXPECT(identityOrientation(initial.orientation));
    EXPECT(initial.log2Zoom == 0.0);
    expectCoherentView(initial, __LINE__);

    const SessionDispatchResult avInitial =
        dispatch(session, timer, SessionInput::setAv(fixtures::referenceAv), now);
    EXPECT(avInitial.outcome == SessionOutcome::Applied);
    EXPECT(avInitial.revision == 1);
    EXPECT(avInitial.effects.requestRepaint);
    EXPECT(!avInitial.effects.runStarted && !avInitial.effects.phaseChanged);
    EXPECT(!avInitial.effects.sourcePopupRequested &&
           !avInitial.effects.resolutionPopupRequested);
    EXPECT(avInitial.effects.timer == TimerAction::None);
    EXPECT(!avInitial.effects.wakeToken && !avInitial.effects.paintToken);
    EXPECT(!timer.armed);

    const auto expectTraceStep = [&](std::size_t index) {
        fixtures::ReferenceStep expected = fixtures::referenceTrace[index];
        expected.state.revision += traceRevisionOffset;
        expectReferenceStep(session.view(), expected, complementaryDisplay, __LINE__);
        EXPECT(identityOrientation(session.view().orientation));
        EXPECT(session.view().log2Zoom == 0.0);
    };

    SessionDispatchResult result =
        dispatch(session, timer, SessionInput::toggle(), now);
    EXPECT(result.outcome == toOutcome(fixtures::referenceTrace[0].outcome));
    EXPECT(result.revision ==
           fixtures::referenceTrace[0].state.revision + traceRevisionOffset);
    EXPECT(result.reason.empty());
    EXPECT(result.effects.runStarted);
    EXPECT(result.effects.phaseChanged);
    EXPECT(result.effects.requestRepaint);
    EXPECT(!result.effects.sourcePopupRequested &&
           !result.effects.resolutionPopupRequested);
    EXPECT(result.effects.timer == TimerAction::Arm);
    EXPECT(result.effects.deadline == deadlineForSlot(1));
    EXPECT(result.effects.wakeToken.has_value());
    if (result.effects.wakeToken) {
        EXPECT(result.effects.wakeToken->kind == CallbackToken::Kind::Wake);
        EXPECT(result.effects.wakeToken->runId == 1);
        EXPECT(result.effects.wakeToken->frame == 0);
    }
    EXPECT(!result.effects.paintToken);
    EXPECT(timer.armed);
    EXPECT(timer.deadline == deadlineForSlot(1));
    expectTraceStep(0);

    now = Clock{1'000'000'000};
    SessionEffects effects = fireWake(session, timer, now);
    EXPECT(effects.requestRepaint);
    EXPECT(!effects.runStarted && !effects.phaseChanged);
    EXPECT(!effects.sourcePopupRequested && !effects.resolutionPopupRequested);
    EXPECT(effects.timer == TimerAction::Arm);
    EXPECT(effects.deadline == deadlineForSlot(61));
    EXPECT(effects.wakeToken.has_value());
    if (effects.wakeToken) {
        EXPECT(effects.wakeToken->kind == CallbackToken::Kind::Wake);
        EXPECT(effects.wakeToken->runId == 1);
        EXPECT(effects.wakeToken->frame == 60);
    }
    EXPECT(!effects.paintToken);
    EXPECT(timer.armed);
    expectTraceStep(1);

    now = deadlineForSlot(61);
    effects = fireWake(session, timer, now);
    EXPECT(effects.requestRepaint);
    EXPECT(!effects.runStarted && !effects.phaseChanged);
    EXPECT(!effects.sourcePopupRequested && !effects.resolutionPopupRequested);
    EXPECT(effects.timer == TimerAction::Arm);
    EXPECT(effects.deadline == independentSlotDeadline(62));
    EXPECT(effects.wakeToken.has_value());
    if (effects.wakeToken) {
        EXPECT(effects.wakeToken->kind == CallbackToken::Kind::Wake);
        EXPECT(effects.wakeToken->runId == 1);
        EXPECT(effects.wakeToken->frame == 61);
    }
    EXPECT(!effects.paintToken);
    EXPECT(timer.armed);
    expectTraceStep(2);

    now = Clock{1'020'000'000};
    result = dispatch(session, timer, SessionInput::toggle(), now);
    EXPECT(result.outcome == toOutcome(fixtures::referenceTrace[3].outcome));
    EXPECT(result.revision ==
           fixtures::referenceTrace[3].state.revision + traceRevisionOffset);
    EXPECT(result.effects.phaseChanged);
    EXPECT(!result.effects.runStarted);
    EXPECT(result.effects.requestRepaint);
    EXPECT(!result.effects.sourcePopupRequested &&
           !result.effects.resolutionPopupRequested);
    EXPECT(result.effects.timer == TimerAction::Cancel);
    EXPECT(!result.effects.wakeToken && !result.effects.paintToken);
    EXPECT(!timer.armed);
    expectTraceStep(3);

    result = dispatch(session, timer, SessionInput::setAv(1.0), now);
    EXPECT(result.outcome == toOutcome(fixtures::referenceTrace[4].outcome));
    EXPECT(result.revision ==
           fixtures::referenceTrace[4].state.revision + traceRevisionOffset);
    EXPECT(result.effects.requestRepaint);
    EXPECT(!result.effects.runStarted && !result.effects.phaseChanged);
    EXPECT(!result.effects.sourcePopupRequested &&
           !result.effects.resolutionPopupRequested);
    EXPECT(result.effects.timer == TimerAction::None);
    EXPECT(!result.effects.wakeToken && !result.effects.paintToken);
    EXPECT(!timer.armed);
    expectTraceStep(4);

    result = dispatch(session, timer, SessionInput::setResolution(5), now);
    EXPECT(result.outcome == toOutcome(fixtures::referenceTrace[5].outcome));
    EXPECT(result.revision ==
           fixtures::referenceTrace[5].state.revision + traceRevisionOffset);
    EXPECT(result.effects.requestRepaint);
    EXPECT(!result.effects.runStarted && !result.effects.phaseChanged);
    EXPECT(!result.effects.sourcePopupRequested &&
           !result.effects.resolutionPopupRequested);
    EXPECT(result.effects.timer == TimerAction::None);
    EXPECT(!result.effects.wakeToken && !result.effects.paintToken);
    EXPECT(!timer.armed);
    expectTraceStep(5);

    now = Clock{2'000'000'000};
    result = dispatch(session, timer, SessionInput::toggle(), now);
    EXPECT(result.outcome == toOutcome(fixtures::referenceTrace[6].outcome));
    EXPECT(result.revision ==
           fixtures::referenceTrace[6].state.revision + traceRevisionOffset);
    EXPECT(result.effects.phaseChanged);
    EXPECT(!result.effects.runStarted);
    EXPECT(result.effects.requestRepaint);
    EXPECT(!result.effects.sourcePopupRequested &&
           !result.effects.resolutionPopupRequested);
    EXPECT(result.effects.timer == TimerAction::Arm);
    EXPECT(result.effects.deadline == Clock{2'013'333'334});
    EXPECT(result.effects.wakeToken.has_value());
    if (result.effects.wakeToken) {
        EXPECT(result.effects.wakeToken->kind == CallbackToken::Kind::Wake);
        EXPECT(result.effects.wakeToken->runId == 1);
        EXPECT(result.effects.wakeToken->frame == 61);
    }
    EXPECT(!result.effects.paintToken);
    EXPECT(timer.armed);
    EXPECT(timer.deadline == Clock{2'013'333'334});
    expectTraceStep(6);

    now = Clock{10'980'000'000};
    effects = fireWake(session, timer, now);
    EXPECT(effects.requestRepaint);
    EXPECT(effects.phaseChanged);
    EXPECT(!effects.runStarted);
    EXPECT(!effects.sourcePopupRequested && !effects.resolutionPopupRequested);
    EXPECT(effects.timer == TimerAction::Cancel);
    EXPECT(!effects.wakeToken && !effects.paintToken);
    EXPECT(effects.deadline == Clock{0});
    EXPECT(!timer.armed);
    EXPECT(session.view().snapshot.phase == RunPhase::Held);
    EXPECT(session.view().snapshot.revision ==
           fixtures::referenceTrace[7].state.revision + traceRevisionOffset);
    expectTraceStep(7);

    now = Clock{11'000'000'000};
    result = dispatch(session, timer, SessionInput::stop(), now);
    EXPECT(result.outcome == SessionOutcome::Applied);
    EXPECT(result.revision ==
           fixtures::referenceTrace[7].state.revision + traceRevisionOffset + 1);
    EXPECT(result.reason.empty());
    EXPECT(result.effects.phaseChanged);
    EXPECT(!result.effects.runStarted);
    EXPECT(result.effects.requestRepaint);
    EXPECT(!result.effects.sourcePopupRequested &&
           !result.effects.resolutionPopupRequested);
    EXPECT(result.effects.timer == TimerAction::Cancel);
    EXPECT(!result.effects.wakeToken && !result.effects.paintToken);
    EXPECT(!timer.armed);
    const FrameView stopped = session.view();
    EXPECT(stopped.snapshot.phase == RunPhase::Stopped);
    EXPECT(stopped.snapshot.frame == 0);
    EXPECT(stopped.snapshot.runId == 1);
    EXPECT(stopped.snapshot.av == 1.0);
    EXPECT(stopped.snapshot.resolution == 5);
    EXPECT(stopped.snapshot.sourceX == 0.0);
    EXPECT(stopped.snapshot.waves.empty());
    EXPECT(stopped.roles.source == SourceRole::Chosen);
    EXPECT(stopped.roles.shells.empty());
    EXPECT(identityOrientation(stopped.orientation));
    EXPECT(stopped.log2Zoom == 0.0);
    expectCoherentView(stopped, __LINE__);
}

void checkTokenLifecycleAndInvalidation()
{
    auto opened = Session::open(makeConfig(false, false, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    const SessionDispatchResult start =
        dispatch(session, timer, SessionInput::toggle(), Clock{0});
    EXPECT(start.outcome == SessionOutcome::Applied);
    EXPECT(start.effects.wakeToken.has_value());
    if (!start.effects.wakeToken)
        return;
    const CallbackToken wakeToken = *start.effects.wakeToken;
    EXPECT(timer.armed);
    EXPECT(timer.token && *timer.token == wakeToken);

    const int armsBeforeEdits = timer.armCount;
    const SessionDispatchResult avEdit =
        dispatch(session, timer, SessionInput::setAv(fixtures::referenceAv), Clock{0});
    EXPECT(avEdit.outcome == SessionOutcome::Applied);
    EXPECT(avEdit.effects.timer == TimerAction::None);
    const SessionDispatchResult resolutionEdit =
        dispatch(session, timer, SessionInput::setResolution(5), Clock{0});
    EXPECT(resolutionEdit.outcome == SessionOutcome::Applied);
    EXPECT(resolutionEdit.effects.timer == TimerAction::None);

    const SessionDispatchResult press = dispatch(
        session, timer,
        SessionInput::pointerInput(PointerInput{PointerAction::Press,
                                                PointerButton::Left,
                                                PointerButton::Left, 10.0, 18.0,
                                                HitTarget::Scene, 10.0}),
        Clock{0});
    expectEmptyEffects(press.effects, __LINE__);
    const SessionDispatchResult orbit = dispatch(
        session, timer,
        SessionInput::pointerInput(PointerInput{PointerAction::Move,
                                                PointerButton::None,
                                                PointerButton::Left, 10.0, 190.0,
                                                HitTarget::Scene, 10.0}),
        Clock{0});
    EXPECT(orbit.outcome == SessionOutcome::Applied);
    EXPECT(orbit.effects.requestRepaint);
    EXPECT(orbit.effects.timer == TimerAction::None);
    const SessionDispatchResult wheel = dispatch(
        session, timer, SessionInput::wheelInput(WheelInput{0.0, 120.0, 0.0, 0.0}),
        Clock{0});
    EXPECT(wheel.outcome == SessionOutcome::Applied);
    EXPECT(wheel.effects.timer == TimerAction::None);
    EXPECT(timer.armCount == armsBeforeEdits);
    EXPECT(timer.armed);
    EXPECT(timer.token && *timer.token == wakeToken);
    EXPECT(timer.deadline == deadlineForSlot(1));

    const FrameView beforeStale = session.view();
    const int armCountBeforeStale = timer.armCount;
    CallbackToken wrongFrame = wakeToken;
    ++wrongFrame.frame;
    EXPECT(isEmptyEffects(deliverWake(session, timer, wrongFrame, Clock{16'666'667})));
    CallbackToken wrongGeneration = wakeToken;
    ++wrongGeneration.generation;
    EXPECT(isEmptyEffects(
        deliverWake(session, timer, wrongGeneration, Clock{16'666'667})));
    CallbackToken wrongRun = wakeToken;
    ++wrongRun.runId;
    EXPECT(isEmptyEffects(deliverWake(session, timer, wrongRun, Clock{16'666'667})));
    CallbackToken wrongKind = wakeToken;
    wrongKind.kind = CallbackToken::Kind::Paint;
    EXPECT(isEmptyEffects(deliverWake(session, timer, wrongKind, Clock{16'666'667})));
    EXPECT(isEmptyEffects(
        deliverPainted(session, timer, wakeToken, Clock{16'666'667})));
    EXPECT(sameView(session.view(), beforeStale));
    EXPECT(timer.armed);
    EXPECT(timer.token && *timer.token == wakeToken);
    EXPECT(timer.deadline == deadlineForSlot(1));
    EXPECT(timer.armCount == armCountBeforeStale);

    const SessionEffects due = fireWake(session, timer, Clock{16'666'667});
    EXPECT(due.requestRepaint);
    EXPECT(due.timer == TimerAction::Arm);
    EXPECT(due.deadline == deadlineForSlot(2));
    EXPECT(session.view().snapshot.frame == 1);
    EXPECT(due.wakeToken.has_value());
    const CallbackToken nextWake =
        due.wakeToken ? *due.wakeToken : CallbackToken{};
    const FrameView afterDue = session.view();
    EXPECT(isEmptyEffects(deliverWake(session, timer, wakeToken, Clock{33'333'334})));
    EXPECT(sameView(session.view(), afterDue));
    EXPECT(timer.armed);
    EXPECT(timer.token && *timer.token == nextWake);
    EXPECT(timer.deadline == deadlineForSlot(2));

    auto pausedOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(pausedOpened.session.has_value());
    if (pausedOpened.session) {
        Session &ps = *pausedOpened.session;
        FakeTimer pt;
        const SessionDispatchResult psStart =
            dispatch(ps, pt, SessionInput::toggle(), Clock{0});
        EXPECT(psStart.outcome == SessionOutcome::Applied);
        const CallbackToken pw1 = psStart.effects.wakeToken
                                      ? *psStart.effects.wakeToken
                                      : CallbackToken{};
        const SessionDispatchResult pause =
            dispatch(ps, pt, SessionInput::toggle(), Clock{5'000'000});
        EXPECT(pause.outcome == SessionOutcome::Applied);
        EXPECT(pause.revision == 2);
        EXPECT(pause.effects.timer == TimerAction::Cancel);
        EXPECT(!pt.armed);
        EXPECT(ps.view().snapshot.phase == RunPhase::Paused);
        const FrameView pausedView = ps.view();
        const SessionEffects staleWake =
            deliverWake(ps, pt, pw1, Clock{16'666'667});
        EXPECT(isEmptyEffects(staleWake));
        EXPECT(sameView(ps.view(), pausedView));
        EXPECT(!pt.armed);

        const SessionDispatchResult resume =
            dispatch(ps, pt, SessionInput::toggle(), Clock{100'000'000});
        EXPECT(resume.outcome == SessionOutcome::Applied);
        EXPECT(resume.revision == 3);
        EXPECT(resume.effects.timer == TimerAction::Arm);
        EXPECT(resume.effects.deadline == Clock{111'666'667});
        EXPECT(resume.effects.wakeToken.has_value());
        const CallbackToken pw2 = resume.effects.wakeToken
                                      ? *resume.effects.wakeToken
                                      : CallbackToken{};
        EXPECT(pw2 != pw1);
        EXPECT(pw2.generation > pw1.generation);
        const FrameView resumedView = ps.view();
        const SessionEffects staleAfterResume =
            deliverWake(ps, pt, pw1, Clock{111'666'667});
        EXPECT(isEmptyEffects(staleAfterResume));
        EXPECT(sameView(ps.view(), resumedView));
        EXPECT(pt.armed);
        EXPECT(pt.token && *pt.token == pw2);
        EXPECT(pt.deadline == Clock{111'666'667});
        const SessionEffects resumeDue = fireWake(ps, pt, Clock{111'666'667});
        EXPECT(resumeDue.requestRepaint);
        EXPECT(ps.view().snapshot.frame == 1);
        EXPECT(ps.view().snapshot.phase == RunPhase::Running);
        EXPECT(ps.view().snapshot.revision == 4);
    }

    auto stoppedOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(stoppedOpened.session.has_value());
    if (stoppedOpened.session) {
        Session &ss = *stoppedOpened.session;
        FakeTimer st;
        const SessionDispatchResult ssStart =
            dispatch(ss, st, SessionInput::toggle(), Clock{0});
        EXPECT(ssStart.effects.wakeToken.has_value());
        const CallbackToken sw1 = ssStart.effects.wakeToken
                                      ? *ssStart.effects.wakeToken
                                      : CallbackToken{};
        const SessionDispatchResult stop =
            dispatch(ss, st, SessionInput::stop(), Clock{1'000'000});
        EXPECT(stop.outcome == SessionOutcome::Applied);
        EXPECT(stop.revision == 2);
        EXPECT(stop.effects.timer == TimerAction::Cancel);
        EXPECT(!st.armed);
        EXPECT(ss.view().snapshot.phase == RunPhase::Stopped);
        const FrameView stoppedView = ss.view();
        EXPECT(isEmptyEffects(deliverWake(ss, st, sw1, Clock{16'666'667})));
        EXPECT(sameView(ss.view(), stoppedView));
        EXPECT(!st.armed);

        const SessionDispatchResult newRun =
            dispatch(ss, st, SessionInput::toggle(), Clock{2'000'000});
        EXPECT(newRun.outcome == SessionOutcome::Applied);
        EXPECT(newRun.revision == 3);
        EXPECT(newRun.effects.runStarted);
        EXPECT(newRun.effects.timer == TimerAction::Arm);
        EXPECT(newRun.effects.deadline == Clock{18'666'667});
        EXPECT(newRun.effects.wakeToken.has_value());
        const CallbackToken sw2 = newRun.effects.wakeToken
                                      ? *newRun.effects.wakeToken
                                      : CallbackToken{};
        EXPECT(sw2.runId == 2);
        EXPECT(sw1.runId == 1);
        EXPECT(sw2 != sw1);
        const FrameView newRunView = ss.view();
        EXPECT(isEmptyEffects(deliverWake(ss, st, sw1, Clock{18'666'667})));
        EXPECT(sameView(ss.view(), newRunView));
        EXPECT(st.armed);
        EXPECT(st.token && *st.token == sw2);
        const SessionEffects newRunDue = fireWake(ss, st, Clock{18'666'667});
        EXPECT(newRunDue.requestRepaint);
        EXPECT(ss.view().snapshot.runId == 2);
        EXPECT(ss.view().snapshot.frame == 1);
        EXPECT(ss.view().snapshot.revision == 4);
    }

    auto slowdownStoppedOpened = Session::open(makeConfig(true, false, 4));
    EXPECT(slowdownStoppedOpened.session.has_value());
    if (slowdownStoppedOpened.session) {
        Session &ss = *slowdownStoppedOpened.session;
        FakeTimer st;
        const SessionDispatchResult ssStart =
            dispatch(ss, st, SessionInput::toggle(), Clock{0});
        EXPECT(ssStart.effects.paintToken.has_value());
        const CallbackToken sp1 = ssStart.effects.paintToken
                                      ? *ssStart.effects.paintToken
                                      : CallbackToken{};
        const SessionDispatchResult stop =
            dispatch(ss, st, SessionInput::stop(), Clock{1'000'000});
        EXPECT(stop.outcome == SessionOutcome::Applied);
        EXPECT(stop.effects.timer == TimerAction::Cancel);
        EXPECT(!st.armed);
        const FrameView stoppedView = ss.view();
        EXPECT(isEmptyEffects(deliverPainted(ss, st, sp1, Clock{2'000'000})));
        EXPECT(sameView(ss.view(), stoppedView));
        EXPECT(!st.armed);
    }

    auto heldOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(heldOpened.session.has_value());
    if (heldOpened.session) {
        Session &hs = *heldOpened.session;
        FakeTimer ht;
        const SessionDispatchResult hsStart =
            dispatch(hs, ht, SessionInput::toggle(), Clock{0});
        EXPECT(hsStart.effects.wakeToken.has_value());
        const CallbackToken hw1 = hsStart.effects.wakeToken
                                      ? *hsStart.effects.wakeToken
                                      : CallbackToken{};
        const SessionEffects held =
            fireWake(hs, ht, Clock{fixtures::overshootElapsedNanoseconds});
        EXPECT(held.phaseChanged);
        EXPECT(held.timer == TimerAction::Cancel);
        EXPECT(!ht.armed);
        EXPECT(hs.view().snapshot.phase == RunPhase::Held);
        const FrameView heldView = hs.view();
        EXPECT(isEmptyEffects(
            deliverWake(hs, ht, hw1, Clock{fixtures::overshootElapsedNanoseconds})));
        EXPECT(sameView(hs.view(), heldView));
        EXPECT(!ht.armed);

        const Clock restartNow{fixtures::overshootElapsedNanoseconds + 1};
        const SessionDispatchResult restart =
            dispatch(hs, ht, SessionInput::toggle(), restartNow);
        EXPECT(restart.outcome == SessionOutcome::Applied);
        EXPECT(restart.effects.runStarted);
        EXPECT(restart.effects.phaseChanged);
        EXPECT(restart.effects.timer == TimerAction::Arm);
        EXPECT(restart.revision == 3);
        const Clock restartDeadline{
            fixtures::overshootElapsedNanoseconds + 1 + 16'666'667};
        EXPECT(restart.effects.deadline == restartDeadline);
        EXPECT(restart.effects.wakeToken.has_value());
        if (restart.effects.wakeToken) {
            EXPECT(restart.effects.wakeToken->runId == 2);
            EXPECT(restart.effects.wakeToken->frame == 0);
        }
        EXPECT(hs.view().snapshot.runId == 2);
        EXPECT(hs.view().snapshot.phase == RunPhase::Running);
        EXPECT(hs.view().snapshot.frame == 0);
        const FrameView restartedView = hs.view();
        EXPECT(isEmptyEffects(deliverWake(hs, ht, hw1, restartDeadline)));
        EXPECT(sameView(hs.view(), restartedView));
        EXPECT(ht.armed);
        EXPECT(ht.deadline == restartDeadline);

        const SessionEffects firstWake = fireWake(hs, ht, restartDeadline);
        EXPECT(firstWake.requestRepaint);
        EXPECT(!firstWake.phaseChanged);
        EXPECT(!firstWake.runStarted);
        EXPECT(firstWake.timer == TimerAction::Arm);
        EXPECT(firstWake.deadline ==
               restartDeadline + (deadlineForSlot(2) - deadlineForSlot(1)));
        EXPECT(firstWake.wakeToken.has_value());
        EXPECT(hs.view().snapshot.runId == 2);
        EXPECT(hs.view().snapshot.phase == RunPhase::Running);
        EXPECT(hs.view().snapshot.frame == 1);
        EXPECT(hs.view().snapshot.revision == 4);
        EXPECT(ht.armed);
        EXPECT(ht.deadline == firstWake.deadline);
    }

    auto heldStopOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(heldStopOpened.session.has_value());
    if (heldStopOpened.session) {
        Session &hs = *heldStopOpened.session;
        FakeTimer ht;
        const SessionDispatchResult hsStart =
            dispatch(hs, ht, SessionInput::toggle(), Clock{0});
        EXPECT(hsStart.effects.wakeToken.has_value());
        const CallbackToken hw1 = hsStart.effects.wakeToken
                                      ? *hsStart.effects.wakeToken
                                      : CallbackToken{};
        EXPECT(fireWake(hs, ht, Clock{fixtures::overshootElapsedNanoseconds})
                   .phaseChanged);
        EXPECT(hs.view().snapshot.phase == RunPhase::Held);
        CallbackToken stalePaint = hw1;
        stalePaint.kind = CallbackToken::Kind::Paint;
        const SessionDispatchResult stop =
            dispatch(hs, ht, SessionInput::stop(),
                     Clock{fixtures::overshootElapsedNanoseconds + 1});
        EXPECT(stop.outcome == SessionOutcome::Applied);
        EXPECT(stop.revision == 3);
        EXPECT(stop.effects.phaseChanged);
        EXPECT(!stop.effects.runStarted);
        EXPECT(stop.effects.requestRepaint);
        EXPECT(stop.effects.timer == TimerAction::Cancel);
        EXPECT(!stop.effects.wakeToken && !stop.effects.paintToken);
        EXPECT(!ht.armed);
        EXPECT(hs.view().snapshot.phase == RunPhase::Stopped);
        EXPECT(hs.view().snapshot.frame == 0);
        EXPECT(hs.view().snapshot.runId == 1);
        expectCoherentView(hs.view(), __LINE__);
        const FrameView stoppedView = hs.view();
        EXPECT(isEmptyEffects(deliverWake(
            hs, ht, hw1, Clock{fixtures::overshootElapsedNanoseconds + 1})));
        EXPECT(sameView(hs.view(), stoppedView));
        EXPECT(!ht.armed);
        EXPECT(isEmptyEffects(deliverPainted(
            hs, ht, stalePaint,
            Clock{fixtures::overshootElapsedNanoseconds + 1})));
        EXPECT(sameView(hs.view(), stoppedView));
        EXPECT(!ht.armed);
    }
}

void checkCameraInEveryPhaseAndPendingPaint()
{
    const auto exercise = [&](Session &session, FakeTimer &timer, bool expectWakeArmed,
                              std::optional<CallbackToken> pendingPaint, Clock now) {
        const FrameView before = session.view();
        const bool armedBefore = timer.armed;
        const std::optional<CallbackToken> tokenBefore = timer.token;
        const Clock deadlineBefore = timer.deadline;
        const int armCountBefore = timer.armCount;
        const int cancelCountBefore = timer.cancelCount;

        const SessionDispatchResult press = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Left, PointerButton::Left,
                20.0, 20.0, HitTarget::Scene, 10.0}),
            now);
        EXPECT(press.outcome == SessionOutcome::Unchanged);
        EXPECT(press.revision == before.snapshot.revision);
        expectEmptyEffects(press.effects, __LINE__);
        const SessionDispatchResult zeroMove = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Move, PointerButton::None, PointerButton::Left,
                20.0, 20.0, HitTarget::Scene, 10.0}),
            now);
        EXPECT(zeroMove.outcome == SessionOutcome::Unchanged);
        EXPECT(zeroMove.revision == before.snapshot.revision);
        expectEmptyEffects(zeroMove.effects, __LINE__);

        const SessionDispatchResult zeroWheel =
            dispatch(session, timer, SessionInput::wheelInput(WheelInput{}), now);
        EXPECT(zeroWheel.outcome == SessionOutcome::Unchanged);
        EXPECT(zeroWheel.revision == before.snapshot.revision);
        expectEmptyEffects(zeroWheel.effects, __LINE__);
        EXPECT(sameView(session.view(), before));

        const SessionDispatchResult orbit = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Move, PointerButton::None, PointerButton::Left,
                20.0, 200.0, HitTarget::Scene, 10.0}),
            now);
        EXPECT(orbit.outcome == SessionOutcome::Applied);
        EXPECT(orbit.revision == before.snapshot.revision);
        EXPECT(orbit.reason.empty());
        EXPECT(orbit.effects.requestRepaint);
        EXPECT(!orbit.effects.runStarted && !orbit.effects.phaseChanged);
        EXPECT(!orbit.effects.sourcePopupRequested &&
               !orbit.effects.resolutionPopupRequested);
        EXPECT(orbit.effects.timer == TimerAction::None);
        EXPECT(!orbit.effects.wakeToken);
        if (pendingPaint)
            EXPECT(orbit.effects.paintToken == pendingPaint);
        else
            EXPECT(!orbit.effects.paintToken);
        const FrameView afterOrbit = session.view();
        EXPECT(!identityOrientation(afterOrbit.orientation));
        EXPECT(afterOrbit.log2Zoom == before.log2Zoom);
        EXPECT(sameSnapshot(afterOrbit.snapshot, before.snapshot));
        EXPECT(afterOrbit.roles.shells == before.roles.shells);
        EXPECT(afterOrbit.roles.source == before.roles.source);
        expectCoherentView(afterOrbit, __LINE__);

        const SessionDispatchResult release = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Left, PointerButton::None,
                20.0, 200.0, HitTarget::Scene, 10.0}),
            now);
        EXPECT(release.outcome == SessionOutcome::Unchanged);
        expectEmptyEffects(release.effects, __LINE__);
        EXPECT(sameSnapshot(session.view().snapshot, before.snapshot));

        const SessionDispatchResult wheel = dispatch(
            session, timer, SessionInput::wheelInput(WheelInput{0.0, 120.0, 0.0, 0.0}),
            now);
        EXPECT(wheel.outcome == SessionOutcome::Applied);
        EXPECT(wheel.revision == before.snapshot.revision);
        EXPECT(wheel.effects.requestRepaint);
        EXPECT(wheel.effects.timer == TimerAction::None);
        EXPECT(!wheel.effects.wakeToken);
        if (pendingPaint)
            EXPECT(wheel.effects.paintToken == pendingPaint);
        else
            EXPECT(!wheel.effects.paintToken);
        const FrameView afterWheel = session.view();
        EXPECT_NEAR(afterWheel.log2Zoom, before.log2Zoom + 0.125, 1e-12);
        EXPECT(afterWheel.orientation.w == afterOrbit.orientation.w &&
               afterWheel.orientation.x == afterOrbit.orientation.x &&
               afterWheel.orientation.y == afterOrbit.orientation.y &&
               afterWheel.orientation.z == afterOrbit.orientation.z);
        EXPECT(sameSnapshot(afterWheel.snapshot, before.snapshot));
        expectCoherentView(afterWheel, __LINE__);

        EXPECT(timer.armed == armedBefore);
        EXPECT(timer.token == tokenBefore);
        EXPECT(timer.deadline == deadlineBefore);
        EXPECT(timer.armCount == armCountBefore);
        EXPECT(timer.cancelCount == cancelCountBefore);

        if (pendingPaint) {
            EXPECT(!timer.armed);
            const SessionEffects arm =
                deliverPainted(session, timer, *pendingPaint, now);
            EXPECT(arm.timer == TimerAction::Arm);
            EXPECT(arm.wakeToken.has_value());
            EXPECT(timer.armed);
            EXPECT(session.view().orientation.w == afterWheel.orientation.w &&
                   session.view().orientation.x == afterWheel.orientation.x &&
                   session.view().orientation.y == afterWheel.orientation.y &&
                   session.view().orientation.z == afterWheel.orientation.z);
            EXPECT(session.view().log2Zoom == afterWheel.log2Zoom);
            EXPECT(sameSnapshot(session.view().snapshot, before.snapshot));
        } else if (expectWakeArmed) {
            EXPECT(timer.armed);
            const Clock deadline = timer.deadline;
            const SessionEffects wakeEffects = fireWake(session, timer, deadline);
            EXPECT(wakeEffects.requestRepaint);
            EXPECT(session.view().snapshot.frame == before.snapshot.frame + 1);
            EXPECT(session.view().snapshot.revision ==
                   before.snapshot.revision + 1);
            EXPECT(session.view().orientation.w == afterWheel.orientation.w &&
                   session.view().orientation.x == afterWheel.orientation.x &&
                   session.view().orientation.y == afterWheel.orientation.y &&
                   session.view().orientation.z == afterWheel.orientation.z);
            EXPECT(session.view().log2Zoom == afterWheel.log2Zoom);
            expectCoherentView(session.view(), __LINE__);
        }
    };

    auto stopped = Session::open(makeConfig(false, false, 4));
    EXPECT(stopped.session.has_value());
    if (stopped.session) {
        FakeTimer timer;
        EXPECT(stopped.session->view().snapshot.phase == RunPhase::Stopped);
        exercise(*stopped.session, timer, false, std::nullopt, Clock{0});
        EXPECT(!timer.armed);
    }

    auto running = Session::open(makeConfig(false, false, 4));
    EXPECT(running.session.has_value());
    if (running.session) {
        FakeTimer timer;
        EXPECT(dispatch(*running.session, timer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        EXPECT(running.session->view().snapshot.phase == RunPhase::Running);
        exercise(*running.session, timer, true, std::nullopt, Clock{0});
        const FrameView carried = running.session->view();
        EXPECT(dispatch(*running.session, timer, SessionInput::stop(), Clock{1})
                   .outcome == SessionOutcome::Applied);
        EXPECT(dispatch(*running.session, timer, SessionInput::toggle(), Clock{2})
                   .outcome == SessionOutcome::Applied);
        EXPECT(running.session->view().snapshot.runId == 2);
        EXPECT(running.session->view().snapshot.frame == 0);
        EXPECT(running.session->view().orientation.w == carried.orientation.w &&
               running.session->view().orientation.x == carried.orientation.x &&
               running.session->view().orientation.y == carried.orientation.y &&
               running.session->view().orientation.z == carried.orientation.z);
        EXPECT(running.session->view().log2Zoom == carried.log2Zoom);
    }

    auto paused = Session::open(makeConfig(false, false, 4));
    EXPECT(paused.session.has_value());
    if (paused.session) {
        FakeTimer timer;
        EXPECT(dispatch(*paused.session, timer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        EXPECT(dispatch(*paused.session, timer, SessionInput::toggle(),
                        Clock{5'000'000}).outcome == SessionOutcome::Applied);
        EXPECT(paused.session->view().snapshot.phase == RunPhase::Paused);
        exercise(*paused.session, timer, false, std::nullopt, Clock{5'000'000});
        EXPECT(!timer.armed);
    }

    auto held = Session::open(makeConfig(false, false, 4));
    EXPECT(held.session.has_value());
    if (held.session) {
        FakeTimer timer;
        EXPECT(dispatch(*held.session, timer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        EXPECT(fireWake(*held.session, timer,
                        Clock{fixtures::overshootElapsedNanoseconds})
                   .phaseChanged);
        EXPECT(held.session->view().snapshot.phase == RunPhase::Held);
        exercise(*held.session, timer, false, std::nullopt,
                 Clock{fixtures::overshootElapsedNanoseconds});
        EXPECT(!timer.armed);
    }

    auto pendingPaint = Session::open(makeConfig(true, false, 4));
    EXPECT(pendingPaint.session.has_value());
    if (pendingPaint.session) {
        FakeTimer timer;
        const SessionDispatchResult start =
            dispatch(*pendingPaint.session, timer, SessionInput::toggle(), Clock{0});
        EXPECT(start.outcome == SessionOutcome::Applied);
        EXPECT(start.effects.paintToken.has_value());
        const std::optional<CallbackToken> token = start.effects.paintToken;
        exercise(*pendingPaint.session, timer, false, token, Clock{0});
    }
}

void checkNonAppliedEditsPreservePendingCallbacks()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    auto drop = Session::open(makeConfig(false, false, 4));
    EXPECT(drop.session.has_value());
    if (drop.session) {
        Session &session = *drop.session;
        FakeTimer timer;
        const SessionDispatchResult start =
            dispatch(session, timer, SessionInput::toggle(), Clock{0});
        EXPECT(start.outcome == SessionOutcome::Applied);
        const FrameView before = session.view();
        const std::optional<CallbackToken> wakeToken = timer.token;
        const Clock deadline = timer.deadline;
        const int armCountBefore = timer.armCount;
        EXPECT(timer.armed);
        EXPECT(deadline == deadlineForSlot(1));
        EXPECT(wakeToken.has_value());

        const SessionDispatchResult rejectedAv =
            dispatch(session, timer, SessionInput::setAv(nan), Clock{0});
        EXPECT(rejectedAv.outcome == SessionOutcome::Rejected);
        EXPECT(rejectedAv.reason == std::string(fixtures::invalidAvCode));
        expectEmptyEffects(rejectedAv.effects, __LINE__);
        const SessionDispatchResult unchangedAv =
            dispatch(session, timer, SessionInput::setAv(0.0), Clock{0});
        EXPECT(unchangedAv.outcome == SessionOutcome::Unchanged);
        expectEmptyEffects(unchangedAv.effects, __LINE__);
        const SessionDispatchResult rejectedResolution =
            dispatch(session, timer, SessionInput::setResolution(3), Clock{0});
        EXPECT(rejectedResolution.outcome == SessionOutcome::Rejected);
        EXPECT(rejectedResolution.reason ==
               std::string(fixtures::invalidResolutionCode));
        expectEmptyEffects(rejectedResolution.effects, __LINE__);
        const SessionDispatchResult unchangedResolution =
            dispatch(session, timer, SessionInput::setResolution(2), Clock{0});
        EXPECT(unchangedResolution.outcome == SessionOutcome::Unchanged);
        expectEmptyEffects(unchangedResolution.effects, __LINE__);

        EXPECT(sameView(session.view(), before));
        EXPECT(timer.armed);
        EXPECT(timer.token == wakeToken);
        EXPECT(timer.deadline == deadline);
        EXPECT(timer.armCount == armCountBefore);
        const SessionEffects due = fireWake(session, timer, deadline);
        EXPECT(due.requestRepaint);
        EXPECT(due.timer == TimerAction::Arm);
        EXPECT(due.deadline == deadlineForSlot(2));
        EXPECT(session.view().snapshot.frame == 1);
        EXPECT(session.view().snapshot.revision == 2);
        EXPECT(timer.armed);
    }

    auto slow = Session::open(makeConfig(true, false, 4));
    EXPECT(slow.session.has_value());
    if (slow.session) {
        Session &session = *slow.session;
        FakeTimer timer;
        const SessionDispatchResult start =
            dispatch(session, timer, SessionInput::toggle(), Clock{0});
        EXPECT(start.outcome == SessionOutcome::Applied);
        EXPECT(start.effects.paintToken.has_value());
        if (start.effects.paintToken) {
            const CallbackToken paintToken = *start.effects.paintToken;
            const FrameView before = session.view();
            EXPECT(!timer.armed);
            const SessionDispatchResult rejectedAv =
                dispatch(session, timer, SessionInput::setAv(nan), Clock{0});
            EXPECT(rejectedAv.outcome == SessionOutcome::Rejected);
            expectEmptyEffects(rejectedAv.effects, __LINE__);
            const SessionDispatchResult unchangedAv =
                dispatch(session, timer, SessionInput::setAv(0.0), Clock{0});
            EXPECT(unchangedAv.outcome == SessionOutcome::Unchanged);
            expectEmptyEffects(unchangedAv.effects, __LINE__);
            const SessionDispatchResult rejectedResolution =
                dispatch(session, timer, SessionInput::setResolution(3), Clock{0});
            EXPECT(rejectedResolution.outcome == SessionOutcome::Rejected);
            expectEmptyEffects(rejectedResolution.effects, __LINE__);
            const SessionDispatchResult unchangedResolution =
                dispatch(session, timer, SessionInput::setResolution(2), Clock{0});
            EXPECT(unchangedResolution.outcome == SessionOutcome::Unchanged);
            expectEmptyEffects(unchangedResolution.effects, __LINE__);
            EXPECT(sameView(session.view(), before));
            EXPECT(!timer.armed);
            const SessionEffects arm =
                deliverPainted(session, timer, paintToken, Clock{0});
            EXPECT(arm.timer == TimerAction::Arm);
            EXPECT(arm.deadline == deadlineForSlot(1));
            EXPECT(arm.wakeToken.has_value());
            EXPECT(timer.armed);
        }
    }
}

void checkTimeArithmeticEdges()
{
    auto negative = Session::open(makeConfig(false, false, 4));
    EXPECT(negative.session.has_value());
    if (negative.session) {
        Session &session = *negative.session;
        FakeTimer timer;
        const SessionDispatchResult start = dispatch(
            session, timer, SessionInput::toggle(), Clock{-1'000'000'000});
        EXPECT(start.outcome == SessionOutcome::Applied);
        EXPECT(start.effects.timer == TimerAction::Arm);
        EXPECT(start.effects.deadline == Clock{-983'333'333});
        EXPECT(timer.armed);
        EXPECT(timer.deadline == Clock{-983'333'333});

        const SessionEffects early =
            fireWake(session, timer, Clock{-990'000'000});
        EXPECT(!early.requestRepaint);
        EXPECT(early.timer == TimerAction::Arm);
        EXPECT(early.deadline == Clock{-983'333'333});
        EXPECT(session.view().snapshot.frame == 0);
        EXPECT(session.view().snapshot.revision == 1);
        EXPECT(timer.armed);
        EXPECT(timer.deadline == Clock{-983'333'333});

        const SessionEffects due =
            fireWake(session, timer, Clock{-983'333'333});
        EXPECT(due.requestRepaint);
        EXPECT(due.timer == TimerAction::Arm);
        EXPECT(due.deadline == Clock{-966'666'666});
        EXPECT(session.view().snapshot.frame == 1);
        EXPECT(session.view().snapshot.revision == 2);

        const SessionEffects crossZero = fireWake(session, timer, Clock{0});
        EXPECT(crossZero.requestRepaint);
        EXPECT(crossZero.timer == TimerAction::Arm);
        EXPECT(crossZero.deadline == Clock{16'666'667});
        EXPECT(session.view().snapshot.frame == 60);
        EXPECT(session.view().snapshot.revision == 3);
    }

    const Clock nearMax = Clock::max() - Clock{1'000'000};
    auto nearMaxDrop = Session::open(makeConfig(false, false, 4));
    EXPECT(nearMaxDrop.session.has_value());
    if (nearMaxDrop.session) {
        FakeTimer timer;
        const SessionDispatchResult start = dispatch(
            *nearMaxDrop.session, timer, SessionInput::toggle(), nearMax);
        EXPECT(start.outcome == SessionOutcome::Applied);
        EXPECT(start.effects.timer == TimerAction::Arm);
        EXPECT(start.effects.deadline == Clock::max());
        EXPECT(timer.armed);
        EXPECT(timer.deadline == Clock::max());
    }

    auto nearMaxSlow = Session::open(makeConfig(true, false, 4));
    EXPECT(nearMaxSlow.session.has_value());
    if (nearMaxSlow.session) {
        FakeTimer timer;
        const SessionDispatchResult start = dispatch(
            *nearMaxSlow.session, timer, SessionInput::toggle(), nearMax);
        EXPECT(start.outcome == SessionOutcome::Applied);
        EXPECT(start.effects.paintToken.has_value());
        if (start.effects.paintToken) {
            const SessionEffects arm = deliverPainted(
                *nearMaxSlow.session, timer, *start.effects.paintToken, nearMax);
            EXPECT(arm.timer == TimerAction::Arm);
            EXPECT(arm.deadline == Clock::max());
            EXPECT(timer.armed);
            EXPECT(timer.deadline == Clock::max());
        }
    }

    auto backwardResume = Session::open(makeConfig(false, false, 4));
    EXPECT(backwardResume.session.has_value());
    if (backwardResume.session) {
        Session &session = *backwardResume.session;
        FakeTimer timer;
        EXPECT(dispatch(session, timer, SessionInput::toggle(), Clock{0}).outcome ==
               SessionOutcome::Applied);
        const SessionDispatchResult pause =
            dispatch(session, timer, SessionInput::toggle(), Clock{20'000'000});
        EXPECT(pause.outcome == SessionOutcome::Applied);
        EXPECT(pause.effects.timer == TimerAction::Cancel);
        const SessionDispatchResult resume =
            dispatch(session, timer, SessionInput::toggle(), Clock{10'000'000});
        EXPECT(resume.outcome == SessionOutcome::Applied);
        EXPECT(resume.effects.timer == TimerAction::Arm);
        EXPECT(resume.effects.deadline == Clock{20'000'000});
        EXPECT(timer.armed);
        EXPECT(timer.deadline == Clock{20'000'000});
        const SessionEffects due = fireWake(session, timer, Clock{20'000'000});
        EXPECT(due.requestRepaint);
        EXPECT(due.timer == TimerAction::Arm);
        EXPECT(due.deadline == independentSlotDeadline(2));
        EXPECT(session.view().snapshot.frame == 1);
        EXPECT(session.view().snapshot.revision == 4);
    }
}

void checkPhaseCommandEdges()
{
    auto heldAv = Session::open(makeConfig(false, false, 4));
    EXPECT(heldAv.session.has_value());
    if (heldAv.session) {
        Session &session = *heldAv.session;
        FakeTimer timer;
        EXPECT(dispatch(session, timer, SessionInput::toggle(), Clock{0}).outcome ==
               SessionOutcome::Applied);
        const SessionEffects held = fireWake(
            session, timer, Clock{fixtures::overshootElapsedNanoseconds});
        EXPECT(held.phaseChanged);
        EXPECT(session.view().snapshot.phase == RunPhase::Held);
        EXPECT(session.view().snapshot.frame == 600);
        EXPECT(session.view().snapshot.revision == 2);
        const Clock now{fixtures::overshootElapsedNanoseconds + 1};
        const SessionDispatchResult avEdit =
            dispatch(session, timer, SessionInput::setAv(0.5), now);
        EXPECT(avEdit.outcome == SessionOutcome::Applied);
        EXPECT(avEdit.revision == 3);
        EXPECT(avEdit.effects.requestRepaint);
        EXPECT(avEdit.effects.timer == TimerAction::None);
        EXPECT(!avEdit.effects.wakeToken && !avEdit.effects.paintToken);
        EXPECT(session.view().snapshot.phase == RunPhase::Held);
        EXPECT(session.view().snapshot.frame == 600);
        EXPECT(session.view().snapshot.av == 0.5);
        EXPECT(!timer.armed);
        const SessionDispatchResult resolutionEdit =
            dispatch(session, timer, SessionInput::setResolution(5), now);
        EXPECT(resolutionEdit.outcome == SessionOutcome::Applied);
        EXPECT(resolutionEdit.revision == 4);
        EXPECT(resolutionEdit.effects.requestRepaint);
        EXPECT(resolutionEdit.effects.timer == TimerAction::None);
        EXPECT(!resolutionEdit.effects.wakeToken &&
               !resolutionEdit.effects.paintToken);
        EXPECT(session.view().snapshot.phase == RunPhase::Held);
        EXPECT(session.view().snapshot.frame == 600);
        EXPECT(session.view().snapshot.resolution == 5);
        EXPECT(!timer.armed);
    }

    auto pausedStop = Session::open(makeConfig(false, false, 4));
    EXPECT(pausedStop.session.has_value());
    if (pausedStop.session) {
        Session &session = *pausedStop.session;
        FakeTimer timer;
        const SessionDispatchResult start =
            dispatch(session, timer, SessionInput::toggle(), Clock{0});
        EXPECT(start.effects.wakeToken.has_value());
        const CallbackToken staleWake = start.effects.wakeToken
                                            ? *start.effects.wakeToken
                                            : CallbackToken{};
        const SessionDispatchResult pause =
            dispatch(session, timer, SessionInput::toggle(), Clock{5'000'000});
        EXPECT(pause.outcome == SessionOutcome::Applied);
        EXPECT(session.view().snapshot.phase == RunPhase::Paused);
        const SessionDispatchResult stop =
            dispatch(session, timer, SessionInput::stop(), Clock{6'000'000});
        EXPECT(stop.outcome == SessionOutcome::Applied);
        EXPECT(stop.revision == 3);
        EXPECT(stop.effects.phaseChanged);
        EXPECT(stop.effects.requestRepaint);
        EXPECT(stop.effects.timer == TimerAction::Cancel);
        EXPECT(!stop.effects.wakeToken && !stop.effects.paintToken);
        EXPECT(!timer.armed);
        EXPECT(session.view().snapshot.phase == RunPhase::Stopped);
        EXPECT(session.view().snapshot.frame == 0);
        EXPECT(session.view().snapshot.runId == 1);
        const FrameView stoppedView = session.view();
        EXPECT(isEmptyEffects(
            deliverWake(session, timer, staleWake, Clock{16'666'667})));
        EXPECT(sameView(session.view(), stoppedView));
        EXPECT(!timer.armed);
    }

    auto slowHeldStop = Session::open(makeConfig(true, false, 4));
    EXPECT(slowHeldStop.session.has_value());
    if (slowHeldStop.session) {
        Session &session = *slowHeldStop.session;
        FakeTimer timer;
        const SessionDispatchResult start =
            dispatch(session, timer, SessionInput::toggle(), Clock{0});
        EXPECT(start.effects.paintToken.has_value());
        if (!start.effects.paintToken)
            return;
        const SessionEffects arm0 = deliverPainted(
            session, timer, *start.effects.paintToken, Clock{0});
        EXPECT(arm0.timer == TimerAction::Arm);
        for (std::int64_t frame = 1; frame <= 599; ++frame) {
            const Clock deadline = independentSlotDeadline(frame);
            const SessionEffects wake = fireWake(session, timer, deadline);
            EXPECT(wake.paintToken.has_value());
            if (!wake.paintToken)
                return;
            const SessionEffects arm =
                deliverPainted(session, timer, *wake.paintToken, deadline);
            EXPECT(arm.timer == TimerAction::Arm);
        }
        EXPECT(session.view().snapshot.frame == 599);
        const SessionEffects held = fireWake(session, timer, Clock{10'000'000'000LL});
        EXPECT(held.phaseChanged);
        EXPECT(held.timer == TimerAction::Cancel);
        EXPECT(session.view().snapshot.phase == RunPhase::Held);
        EXPECT(session.view().snapshot.frame == 600);
        EXPECT(session.view().snapshot.revision == 601);
        const SessionDispatchResult stop = dispatch(
            session, timer, SessionInput::stop(), Clock{10'000'000'001LL});
        EXPECT(stop.outcome == SessionOutcome::Applied);
        EXPECT(stop.revision == 602);
        EXPECT(stop.effects.phaseChanged);
        EXPECT(stop.effects.requestRepaint);
        EXPECT(stop.effects.timer == TimerAction::Cancel);
        EXPECT(!stop.effects.wakeToken && !stop.effects.paintToken);
        EXPECT(!timer.armed);
        EXPECT(session.view().snapshot.phase == RunPhase::Stopped);
        EXPECT(session.view().snapshot.frame == 0);
        EXPECT(session.view().snapshot.runId == 1);
        EXPECT(session.view().snapshot.av == 0.0);
        expectCoherentView(session.view(), __LINE__);
    }
}

void checkRetainedViewCopyIndependence()
{
    auto opened = Session::open(makeConfig(false, false, 4));
    EXPECT(opened.session.has_value());
    if (!opened.session)
        return;
    Session &session = *opened.session;
    FakeTimer timer;
    EXPECT(dispatch(session, timer, SessionInput::setAv(0.5), Clock{0}).outcome ==
           SessionOutcome::Applied);
    EXPECT(dispatch(session, timer, SessionInput::toggle(), Clock{0}).outcome ==
           SessionOutcome::Applied);
    const Clock wakeTime = independentSlotDeadline(61);
    const SessionEffects advanced = fireWake(session, timer, wakeTime);
    EXPECT(advanced.requestRepaint);
    EXPECT(session.view().snapshot.frame == 61);
    EXPECT(!session.view().snapshot.waves.empty());

    const FrameView before = session.view();
    FrameView retained = before;
    FrameView edited = retained;
    edited.snapshot.runId = 99;
    edited.snapshot.revision = 123;
    edited.snapshot.phase = RunPhase::Held;
    edited.snapshot.frame = 599;
    edited.snapshot.av = 2.5;
    edited.snapshot.resolution = 10;
    edited.snapshot.alternating = false;
    edited.snapshot.sourcePhase = SourcePhase::Complementary;
    edited.snapshot.sourceX = 42.0;
    edited.snapshot.waves.clear();
    edited.snapshot.waves.push_back(WaveGeometry{7, 9.0, 0.5, 10, 0.7});
    edited.roles.source = SourceRole::Paired;
    edited.roles.shells.clear();
    edited.roles.shells.push_back(ShellRole::Hidden);
    edited.orientation = Quaternion{0.0, 1.0, 0.0, 0.0};
    edited.log2Zoom = 4.5;
    edited.previewCount = 5;
    edited.complementaryDisplay = true;

    EXPECT(!sameView(edited, before));
    EXPECT(sameView(retained, before));
    EXPECT(sameView(session.view(), before));
    expectCoherentView(session.view(), __LINE__);

    EXPECT(dispatch(session, timer, SessionInput::setAv(1.25), wakeTime).outcome ==
           SessionOutcome::Applied);
    const FrameView afterEdit = session.view();
    EXPECT(afterEdit.snapshot.revision == before.snapshot.revision + 1);
    EXPECT(afterEdit.snapshot.av == 1.25);
    EXPECT(!sameSnapshot(afterEdit.snapshot, before.snapshot));
    EXPECT(sameView(retained, before));
    EXPECT(edited.snapshot.frame == 599);
    EXPECT(edited.snapshot.waves.size() == 1);

    const SessionDispatchResult wheel = dispatch(
        session, timer,
        SessionInput::wheelInput(WheelInput{0.0, 480.0, 0.0, 0.0}), wakeTime);
    EXPECT(wheel.outcome == SessionOutcome::Applied);
    EXPECT(session.view().log2Zoom == 0.5);
    EXPECT(retained.log2Zoom == before.log2Zoom);
    EXPECT(edited.log2Zoom == 4.5);

    const FrameView liveBeforeCopyEdit = session.view();
    retained.snapshot.sourceX = -100.0;
    retained.snapshot.waves.clear();
    retained.snapshot.waves.push_back(WaveGeometry{11, 1.0, 2.0, 3, 4.0});
    retained.roles.source = SourceRole::Paired;
    retained.roles.shells.clear();
    retained.roles.shells.push_back(ShellRole::Paired);
    retained.orientation.w = 0.0;
    retained.log2Zoom = -8.0;
    retained.previewCount = 3;
    retained.complementaryDisplay = !liveBeforeCopyEdit.complementaryDisplay;
    EXPECT(sameView(session.view(), liveBeforeCopyEdit));
    EXPECT(edited.snapshot.frame == 599);
    EXPECT(edited.snapshot.waves.size() == 1);
    EXPECT(edited.roles.shells.size() == 1 &&
           edited.roles.shells[0] == ShellRole::Hidden);
    EXPECT(edited.log2Zoom == 4.5);

    StartupSettings settingsCopy = opened.settings;
    settingsCopy.display.previewCount = 1;
    settingsCopy.frameHandling = FrameHandling::Slowdown;
    EXPECT(opened.settings.display.previewCount == 4);
    EXPECT(opened.settings.frameHandling == FrameHandling::Drop);
}

void checkMoveSemantics()
{
    auto first = Session::open(makeConfig(false, false, 4));
    auto second = Session::open(makeConfig(true, true, 3));
    EXPECT(first.session.has_value() && second.session.has_value());
    if (!first.session || !second.session)
        return;
    FakeTimer firstTimer;
    EXPECT(dispatch(*first.session, firstTimer, SessionInput::setAv(0.5), Clock{0})
               .outcome == SessionOutcome::Applied);
    const FrameView firstView = first.session->view();
    std::optional<Session> moved(std::move(*first.session));
    EXPECT(moved.has_value());
    if (!moved)
        return;
    EXPECT(sameView(moved->view(), firstView));

    *second.session = std::move(*moved);
    EXPECT(sameView(second.session->view(), firstView));
    FakeTimer secondTimer;
    const SessionDispatchResult movedStart =
        dispatch(*second.session, secondTimer, SessionInput::toggle(), Clock{0});
    EXPECT(movedStart.outcome == SessionOutcome::Applied);
    EXPECT(movedStart.revision == 2);
    EXPECT(movedStart.effects.timer == TimerAction::Arm);
    EXPECT(movedStart.effects.deadline == deadlineForSlot(1));
    EXPECT(second.session->view().snapshot.phase == RunPhase::Running);
    EXPECT(second.session->view().snapshot.av == 0.5);
    EXPECT(second.session->view().previewCount == 4);
    EXPECT(!second.session->view().complementaryDisplay);
}

void checkGestureResetOnStopAndStart()
{
    auto stopStartOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(stopStartOpened.session.has_value());
    if (stopStartOpened.session) {
        Session &session = *stopStartOpened.session;
        FakeTimer timer;
        EXPECT(dispatch(session, timer, SessionInput::toggle(), Clock{0}).outcome ==
               SessionOutcome::Applied);
        const SessionDispatchResult press = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Left, PointerButton::Left,
                480.0, 320.0, HitTarget::Source, 10.0}),
            Clock{0});
        EXPECT(press.outcome == SessionOutcome::Unchanged);
        expectEmptyEffects(press.effects, __LINE__);
        const SessionDispatchResult stop =
            dispatch(session, timer, SessionInput::stop(), Clock{1'000'000});
        EXPECT(stop.outcome == SessionOutcome::Applied);
        const SessionDispatchResult start =
            dispatch(session, timer, SessionInput::toggle(), Clock{2'000'000});
        EXPECT(start.outcome == SessionOutcome::Applied);
        const FrameView beforeRelease = session.view();
        const SessionDispatchResult release = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Left, PointerButton::None,
                480.0, 320.0, HitTarget::Source, 10.0}),
            Clock{2'000'000});
        EXPECT(release.outcome == SessionOutcome::Unchanged);
        EXPECT(!release.effects.sourcePopupRequested);
        expectEmptyEffects(release.effects, __LINE__);
        EXPECT(sameView(session.view(), beforeRelease));
    }

    auto startOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(startOpened.session.has_value());
    if (startOpened.session) {
        Session &session = *startOpened.session;
        FakeTimer timer;
        const SessionDispatchResult press = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Left, PointerButton::Left,
                480.0, 320.0, HitTarget::Source, 10.0}),
            Clock{0});
        expectEmptyEffects(press.effects, __LINE__);
        const SessionDispatchResult start =
            dispatch(session, timer, SessionInput::toggle(), Clock{0});
        EXPECT(start.outcome == SessionOutcome::Applied);
        const FrameView afterStart = session.view();
        const SessionDispatchResult release = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Left, PointerButton::None,
                480.0, 320.0, HitTarget::Source, 10.0}),
            Clock{0});
        EXPECT(release.outcome == SessionOutcome::Unchanged);
        EXPECT(!release.effects.sourcePopupRequested);
        expectEmptyEffects(release.effects, __LINE__);
        EXPECT(sameView(session.view(), afterStart));
    }

    auto dragOpened = Session::open(makeConfig(false, false, 4));
    EXPECT(dragOpened.session.has_value());
    if (dragOpened.session) {
        Session &session = *dragOpened.session;
        FakeTimer timer;
        EXPECT(dispatch(session, timer, SessionInput::toggle(), Clock{0}).outcome ==
               SessionOutcome::Applied);
        const SessionDispatchResult press = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Left, PointerButton::Left,
                10.0, 10.0, HitTarget::Scene, 10.0}),
            Clock{0});
        expectEmptyEffects(press.effects, __LINE__);
        const SessionDispatchResult drag = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Move, PointerButton::None, PointerButton::Left,
                30.0, 10.0, HitTarget::Scene, 10.0}),
            Clock{0});
        EXPECT(drag.outcome == SessionOutcome::Applied);
        EXPECT(drag.effects.requestRepaint);
        EXPECT(!identityOrientation(session.view().orientation));
        const SessionDispatchResult stop =
            dispatch(session, timer, SessionInput::stop(), Clock{1'000'000});
        EXPECT(stop.outcome == SessionOutcome::Applied);
        const FrameView afterStop = session.view();
        const SessionDispatchResult move = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Move, PointerButton::None, PointerButton::Left,
                60.0, 10.0, HitTarget::Scene, 10.0}),
            Clock{1'000'000});
        EXPECT(move.outcome == SessionOutcome::Unchanged);
        expectEmptyEffects(move.effects, __LINE__);
        EXPECT(sameView(session.view(), afterStop));
    }
}

void checkDegenerateCameraWheelAndPopups()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const auto exercise = [&](Session &session, FakeTimer &timer,
                              std::optional<CallbackToken> pendingPaint, Clock now) {
        const FrameView before = session.view();
        const bool armedBefore = timer.armed;
        const std::optional<CallbackToken> tokenBefore = timer.token;
        const Clock deadlineBefore = timer.deadline;
        const int armCountBefore = timer.armCount;
        const int cancelCountBefore = timer.cancelCount;
        const auto expectTimerUnchanged = [&]() {
            EXPECT(timer.armed == armedBefore);
            EXPECT(timer.token == tokenBefore);
            EXPECT(timer.deadline == deadlineBefore);
            EXPECT(timer.armCount == armCountBefore);
            EXPECT(timer.cancelCount == cancelCountBefore);
        };
        const auto expectNoObservableChange = [&](const SessionDispatchResult &result) {
            EXPECT(result.outcome == SessionOutcome::Unchanged);
            EXPECT(result.revision == before.snapshot.revision);
            EXPECT(result.reason.empty());
            expectEmptyEffects(result.effects, __LINE__);
            EXPECT(sameView(session.view(), before));
            expectTimerUnchanged();
        };

        const SessionDispatchResult horizontal = dispatch(
            session, timer, SessionInput::wheelInput(WheelInput{120.0, 0.0, 0.0, 0.0}),
            now);
        expectNoObservableChange(horizontal);
        const SessionDispatchResult nanAngle = dispatch(
            session, timer, SessionInput::wheelInput(WheelInput{0.0, nan, 0.0, 0.0}),
            now);
        expectNoObservableChange(nanAngle);
        const SessionDispatchResult nanPixel = dispatch(
            session, timer, SessionInput::wheelInput(WheelInput{0.0, 0.0, 0.0, nan}),
            now);
        expectNoObservableChange(nanPixel);

        const SessionDispatchResult nanPress = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Left, PointerButton::Left,
                nan, nan, HitTarget::Scene, 10.0}),
            now);
        expectNoObservableChange(nanPress);
        const SessionDispatchResult nanMove = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Move, PointerButton::None, PointerButton::Left,
                nan, 20.0, HitTarget::Scene, 10.0}),
            now);
        expectNoObservableChange(nanMove);
        const SessionDispatchResult nanRelease = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Left, PointerButton::None,
                20.0, 20.0, HitTarget::Scene, 10.0}),
            now);
        expectNoObservableChange(nanRelease);

        const SessionDispatchResult rightPress = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Right, PointerButton::Right,
                100.0, 100.0, HitTarget::Scene, 10.0}),
            now);
        EXPECT(rightPress.outcome == SessionOutcome::Applied);
        EXPECT(rightPress.revision == before.snapshot.revision);
        EXPECT(rightPress.reason.empty());
        EXPECT(rightPress.effects.resolutionPopupRequested);
        EXPECT(!rightPress.effects.sourcePopupRequested);
        EXPECT(!rightPress.effects.requestRepaint);
        EXPECT(rightPress.effects.timer == TimerAction::None);
        EXPECT(!rightPress.effects.wakeToken && !rightPress.effects.paintToken);
        EXPECT(sameView(session.view(), before));
        expectTimerUnchanged();
        const SessionDispatchResult rightRelease = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Right, PointerButton::None,
                100.0, 100.0, HitTarget::Scene, 10.0}),
            now);
        expectNoObservableChange(rightRelease);

        const SessionDispatchResult sourcePress = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Left, PointerButton::Left,
                480.0, 320.0, HitTarget::Source, 10.0}),
            now);
        expectNoObservableChange(sourcePress);
        const SessionDispatchResult sourceRelease = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Left, PointerButton::None,
                480.0, 320.0, HitTarget::Source, 10.0}),
            now);
        EXPECT(sourceRelease.outcome == SessionOutcome::Applied);
        EXPECT(sourceRelease.revision == before.snapshot.revision);
        EXPECT(sourceRelease.reason.empty());
        EXPECT(sourceRelease.effects.sourcePopupRequested);
        EXPECT(!sourceRelease.effects.resolutionPopupRequested);
        EXPECT(!sourceRelease.effects.requestRepaint);
        EXPECT(sourceRelease.effects.timer == TimerAction::None);
        EXPECT(!sourceRelease.effects.wakeToken && !sourceRelease.effects.paintToken);
        EXPECT(sameView(session.view(), before));
        expectTimerUnchanged();

        const SessionDispatchResult overlaySourcePress = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Press, PointerButton::Left, PointerButton::Left,
                480.0, 320.0, HitTarget::Source, 10.0}),
            now);
        expectNoObservableChange(overlaySourcePress);
        const SessionDispatchResult overlayRelease = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Left, PointerButton::None,
                480.0, 320.0, HitTarget::Overlay, 10.0}),
            now);
        expectNoObservableChange(overlayRelease);
        const SessionDispatchResult clearedSourceRelease = dispatch(
            session, timer,
            SessionInput::pointerInput(PointerInput{
                PointerAction::Release, PointerButton::Left, PointerButton::None,
                480.0, 320.0, HitTarget::Source, 10.0}),
            now);
        expectNoObservableChange(clearedSourceRelease);

        const auto checkClamp = [&](double delta, double expectedZoom) {
            const SessionDispatchResult result = dispatch(
                session, timer, SessionInput::wheelInput(WheelInput{0.0, delta, 0.0, 0.0}),
                now);
            EXPECT(result.outcome == SessionOutcome::Applied);
            EXPECT(result.revision == before.snapshot.revision);
            EXPECT(result.reason.empty());
            EXPECT(result.effects.requestRepaint);
            EXPECT(!result.effects.runStarted && !result.effects.phaseChanged);
            EXPECT(!result.effects.sourcePopupRequested &&
                   !result.effects.resolutionPopupRequested);
            EXPECT(result.effects.timer == TimerAction::None);
            EXPECT(!result.effects.wakeToken);
            if (pendingPaint)
                EXPECT(result.effects.paintToken == pendingPaint);
            else
                EXPECT(!result.effects.paintToken);
            EXPECT(sameSnapshot(session.view().snapshot, before.snapshot));
            EXPECT_NEAR(session.view().log2Zoom, expectedZoom, 1e-12);
            expectCoherentView(session.view(), __LINE__);
            expectTimerUnchanged();
        };
        checkClamp(1e12, 12.0);
        checkClamp(-1e12, -12.0);
    };

    auto stopped = Session::open(makeConfig(false, false, 4));
    EXPECT(stopped.session.has_value());
    if (stopped.session) {
        FakeTimer timer;
        exercise(*stopped.session, timer, std::nullopt, Clock{0});
        EXPECT(!timer.armed);
    }

    auto running = Session::open(makeConfig(false, false, 4));
    EXPECT(running.session.has_value());
    if (running.session) {
        FakeTimer timer;
        EXPECT(dispatch(*running.session, timer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        exercise(*running.session, timer, std::nullopt, Clock{0});
        EXPECT(timer.armed);
    }

    auto paused = Session::open(makeConfig(false, false, 4));
    EXPECT(paused.session.has_value());
    if (paused.session) {
        FakeTimer timer;
        EXPECT(dispatch(*paused.session, timer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        EXPECT(dispatch(*paused.session, timer, SessionInput::toggle(),
                        Clock{5'000'000}).outcome == SessionOutcome::Applied);
        exercise(*paused.session, timer, std::nullopt, Clock{5'000'000});
        EXPECT(!timer.armed);
    }

    auto held = Session::open(makeConfig(false, false, 4));
    EXPECT(held.session.has_value());
    if (held.session) {
        FakeTimer timer;
        EXPECT(dispatch(*held.session, timer, SessionInput::toggle(), Clock{0})
                   .outcome == SessionOutcome::Applied);
        EXPECT(fireWake(*held.session, timer,
                        Clock{fixtures::overshootElapsedNanoseconds})
                   .phaseChanged);
        exercise(*held.session, timer, std::nullopt,
                 Clock{fixtures::overshootElapsedNanoseconds});
        EXPECT(!timer.armed);
    }

    auto pendingPaint = Session::open(makeConfig(true, false, 4));
    EXPECT(pendingPaint.session.has_value());
    if (pendingPaint.session) {
        FakeTimer timer;
        const SessionDispatchResult start =
            dispatch(*pendingPaint.session, timer, SessionInput::toggle(), Clock{0});
        EXPECT(start.outcome == SessionOutcome::Applied);
        EXPECT(start.effects.paintToken.has_value());
        const std::optional<CallbackToken> token = start.effects.paintToken;
        exercise(*pendingPaint.session, timer, token, Clock{0});
        EXPECT(!timer.armed);
        if (token) {
            const SessionEffects arm =
                deliverPainted(*pendingPaint.session, timer, *token, Clock{0});
            EXPECT(arm.timer == TimerAction::Arm);
            EXPECT(arm.wakeToken.has_value());
            EXPECT(timer.armed);
        }
    }
}

} // namespace

int main()
{
    checkOpenDiagnosticsAndInitialView();
    checkDispatchOrderCoherenceAndValidation();
    checkDropDeadlinesEarlyWakeDelayedAndCap();
    checkSlowdownPaintAndArming();
    checkSlowdownFullRunAndResume();
    checkPauseResumeFractionalSlot();
    runReferenceTrace(false);
    runReferenceTrace(true);
    checkTokenLifecycleAndInvalidation();
    checkCameraInEveryPhaseAndPendingPaint();
    checkGestureResetOnStopAndStart();
    checkDegenerateCameraWheelAndPopups();
    checkNonAppliedEditsPreservePendingCallbacks();
    checkTimeArithmeticEdges();
    checkPhaseCommandEdges();
    checkRetainedViewCopyIndependence();
    checkMoveSemantics();

    if (failures != 0) {
        std::cerr << failures << " session check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "session-test: all checks passed\n";
    return EXIT_SUCCESS;
}
