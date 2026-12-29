// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"

#include "input.h"

#include "chaos/simulation/schedule.h"
#include "chaos/simulation/simulation.h"

#include <limits>
#include <utility>

namespace chaos::interaction {
namespace {

using Clock = std::chrono::nanoseconds;

Clock addNonNegativeSaturating(Clock base, Clock delta)
{
    if (delta <= Clock::zero())
        return base;
    const Clock maximum = Clock::max();
    if (base > maximum - delta)
        return maximum;
    return base + delta;
}

// Exact non-negative difference now - since, saturating at Clock::max().
Clock nonNegativeDelta(Clock now, Clock since)
{
    if (now <= since)
        return Clock::zero();
    const auto nowCount = now.count();
    const auto sinceCount = since.count();
    if (sinceCount >= 0)
        return Clock{nowCount - sinceCount};

    const auto maxMagnitude =
        static_cast<unsigned long long>(Clock::max().count());
    const unsigned long long sinceMagnitude =
        static_cast<unsigned long long>(-(sinceCount + 1)) + 1ULL;
    if (nowCount < 0) {
        const unsigned long long nowMagnitude =
            static_cast<unsigned long long>(-(nowCount + 1)) + 1ULL;
        return Clock{static_cast<Clock::rep>(sinceMagnitude - nowMagnitude)};
    }
    const unsigned long long nowMagnitude =
        static_cast<unsigned long long>(nowCount);
    if (sinceMagnitude > maxMagnitude ||
        nowMagnitude > maxMagnitude - sinceMagnitude)
        return Clock::max();
    return Clock{static_cast<Clock::rep>(nowMagnitude + sinceMagnitude)};
}

SessionOutcome mapOutcome(simulation::Outcome outcome)
{
    switch (outcome) {
    case simulation::Outcome::Applied:
        return SessionOutcome::Applied;
    case simulation::Outcome::Unchanged:
        return SessionOutcome::Unchanged;
    case simulation::Outcome::Rejected:
        return SessionOutcome::Rejected;
    }
    return SessionOutcome::Rejected;
}

} // namespace

struct Session::Impl
{
    Impl(simulation::StartupSettings startup, simulation::Simulation created)
        : settings(std::move(startup)),
          simulation(std::move(created)),
          schedule(settings.frameHandling)
    {
    }

    Clock elapsedAt(Clock now) const
    {
        if (!runningSince)
            return accumulated;
        return addNonNegativeSaturating(accumulated,
                                        nonNegativeDelta(now, *runningSince));
    }

    Clock monotonicBase(Clock now) const
    {
        return lastNow && now < *lastNow ? *lastNow : now;
    }

    void commitElapsed(Clock now)
    {
        accumulated = elapsedAt(now);
        if (!lastNow || now > *lastNow)
            lastNow = now;
        if (runningSince && now > *runningSince)
            runningSince = now;
    }

    void clearGesture()
    {
        inputEngine.dispatch(PointerInput{PointerAction::Cancel});
    }

    CallbackToken issueToken(CallbackToken::Kind kind, std::uint64_t runId,
                             simulation::Frame frame)
    {
        ++generation;
        return CallbackToken{runId, frame, generation, kind};
    }

    void armWake(SessionEffects &effects, Clock now)
    {
        commitElapsed(now);
        const Clock elapsed = elapsedAt(now);
        const Clock next = schedule.nextDeadline();
        const Clock delay = next > elapsed ? next - elapsed : Clock::zero();
        const simulation::Snapshot snapshot = simulation.snapshot();
        const CallbackToken token =
            issueToken(CallbackToken::Kind::Wake, snapshot.runId, snapshot.frame);
        pendingWake = token;
        effects.timer = TimerAction::Arm;
        // Anchor to the monotonic high-water mark so a backward sample cannot
        // pull the absolute deadline earlier than the active time implies.
        effects.deadline = addNonNegativeSaturating(monotonicBase(now), delay);
        effects.wakeToken = token;
    }

    void issuePaint(SessionEffects &effects, const simulation::Snapshot &snapshot)
    {
        pendingPaint.reset();
        const CallbackToken token =
            issueToken(CallbackToken::Kind::Paint, snapshot.runId, snapshot.frame);
        pendingPaint = token;
        effects.paintToken = token;
    }

    SessionDispatchResult dispatch(const SessionInput &input, Clock now)
    {
        switch (input.kind) {
        case SessionInputKind::Pointer: {
            const PointerEffects pointerEffects =
                inputEngine.dispatch(input.pointer);
            SessionDispatchResult result;
            result.revision = simulation.snapshot().revision;
            result.effects.sourcePopupRequested = pointerEffects.requestSourcePopup;
            result.effects.resolutionPopupRequested =
                pointerEffects.requestResolutionPopup;
            result.effects.requestRepaint = pointerEffects.cameraChanged;
            if (result.effects.requestRepaint && pendingPaint)
                result.effects.paintToken = pendingPaint;
            result.outcome =
                (pointerEffects.cameraChanged || pointerEffects.requestSourcePopup ||
                 pointerEffects.requestResolutionPopup)
                    ? SessionOutcome::Applied
                    : SessionOutcome::Unchanged;
            return result;
        }

        case SessionInputKind::Wheel: {
            const bool changed = inputEngine.dispatchWheel(input.wheel);
            SessionDispatchResult result;
            result.revision = simulation.snapshot().revision;
            result.effects.requestRepaint = changed;
            if (changed && pendingPaint)
                result.effects.paintToken = pendingPaint;
            result.outcome =
                changed ? SessionOutcome::Applied : SessionOutcome::Unchanged;
            return result;
        }

        case SessionInputKind::SetAv: {
            const simulation::ApplyResult applied =
                simulation.apply(simulation::Command::setAv(input.av));
            SessionDispatchResult result;
            result.outcome = mapOutcome(applied.outcome);
            result.revision = applied.revision;
            result.reason = applied.reason;
            if (applied.outcome == simulation::Outcome::Applied) {
                result.effects.requestRepaint = true;
                if (pendingPaint)
                    result.effects.paintToken = pendingPaint;
            }
            return result;
        }

        case SessionInputKind::SetResolution: {
            const simulation::ApplyResult applied =
                simulation.apply(simulation::Command::setResolution(input.resolution));
            SessionDispatchResult result;
            result.outcome = mapOutcome(applied.outcome);
            result.revision = applied.revision;
            result.reason = applied.reason;
            if (applied.outcome == simulation::Outcome::Applied) {
                result.effects.requestRepaint = true;
                if (pendingPaint)
                    result.effects.paintToken = pendingPaint;
            }
            return result;
        }

        case SessionInputKind::Toggle:
            return dispatchToggle(now);

        case SessionInputKind::Stop:
            return dispatchStop();
        }
        SessionDispatchResult fallback;
        fallback.revision = simulation.snapshot().revision;
        return fallback;
    }

    SessionDispatchResult dispatchToggle(Clock now)
    {
        const simulation::Snapshot before = simulation.snapshot();
        simulation::Command command = simulation::Command::start();
        switch (before.phase) {
        case simulation::RunPhase::Stopped:
        case simulation::RunPhase::Held:
            command = simulation::Command::start();
            break;
        case simulation::RunPhase::Running:
            command = simulation::Command::pause();
            break;
        case simulation::RunPhase::Paused:
            command = simulation::Command::resume();
            break;
        }

        const simulation::ApplyResult applied = simulation.apply(command);
        SessionDispatchResult result;
        result.outcome = mapOutcome(applied.outcome);
        result.revision = applied.revision;
        result.reason = applied.reason;
        if (applied.outcome != simulation::Outcome::Applied)
            return result;

        switch (command.type) {
        case simulation::CommandType::Start:
            clearGesture();
            pendingWake.reset();
            pendingPaint.reset();
            schedule = simulation::FrameSchedule(settings.frameHandling);
            accumulated = Clock::zero();
            runningSince = now;
            lastNow = now;
            result.effects.requestRepaint = true;
            result.effects.runStarted = true;
            result.effects.phaseChanged = true;
            if (settings.frameHandling == simulation::FrameHandling::Drop) {
                armWake(result.effects, now);
            } else {
                issuePaint(result.effects, simulation.snapshot());
            }
            break;

        case simulation::CommandType::Pause:
            commitElapsed(now);
            runningSince.reset();
            pendingWake.reset();
            pendingPaint.reset();
            result.effects.requestRepaint = true;
            result.effects.phaseChanged = true;
            result.effects.timer = TimerAction::Cancel;
            break;

        case simulation::CommandType::Resume:
            pendingWake.reset();
            pendingPaint.reset();
            runningSince = monotonicBase(now);
            result.effects.requestRepaint = true;
            result.effects.phaseChanged = true;
            if (settings.frameHandling == simulation::FrameHandling::Drop) {
                armWake(result.effects, now);
            } else {
                issuePaint(result.effects, simulation.snapshot());
            }
            break;

        case simulation::CommandType::Stop:
        case simulation::CommandType::SetAv:
        case simulation::CommandType::SetResolution:
            break;
        }
        return result;
    }

    SessionDispatchResult dispatchStop()
    {
        const simulation::ApplyResult applied =
            simulation.apply(simulation::Command::stop());
        SessionDispatchResult result;
        result.outcome = mapOutcome(applied.outcome);
        result.revision = applied.revision;
        result.reason = applied.reason;
        if (applied.outcome != simulation::Outcome::Applied)
            return result;

        clearGesture();
        schedule = simulation::FrameSchedule(settings.frameHandling);
        accumulated = Clock::zero();
        runningSince.reset();
        lastNow.reset();
        pendingWake.reset();
        pendingPaint.reset();
        result.effects.requestRepaint = true;
        result.effects.phaseChanged = true;
        result.effects.timer = TimerAction::Cancel;
        return result;
    }

    SessionEffects wake(const CallbackToken &token, Clock now)
    {
        SessionEffects effects;
        if (token.kind != CallbackToken::Kind::Wake || !pendingWake ||
            !(*pendingWake == token))
            return effects;

        const simulation::Snapshot current = simulation.snapshot();
        if (current.phase != simulation::RunPhase::Running ||
            current.runId != token.runId || current.frame != token.frame)
            return effects;

        pendingWake.reset();
        const Clock elapsed = elapsedAt(now);
        const simulation::Frame dueFrames = schedule.due(current.frame, elapsed);
        commitElapsed(now);

        if (dueFrames > 0) {
            const simulation::ApplyResult advanced = simulation.advance(dueFrames);
            if (advanced.outcome != simulation::Outcome::Applied) {
                armWake(effects, now);
                return effects;
            }
        }

        const simulation::Snapshot after = simulation.snapshot();
        if (after.phase == simulation::RunPhase::Held) {
            runningSince.reset();
            pendingWake.reset();
            pendingPaint.reset();
            effects.requestRepaint = true;
            effects.phaseChanged = true;
            effects.timer = TimerAction::Cancel;
            return effects;
        }

        if (dueFrames == 0) {
            armWake(effects, now);
            return effects;
        }

        effects.requestRepaint = true;
        if (settings.frameHandling == simulation::FrameHandling::Drop) {
            armWake(effects, now);
        } else {
            issuePaint(effects, after);
        }
        return effects;
    }

    SessionEffects painted(const CallbackToken &token, Clock now)
    {
        SessionEffects effects;
        if (token.kind != CallbackToken::Kind::Paint || !pendingPaint ||
            !(*pendingPaint == token))
            return effects;

        const simulation::Snapshot current = simulation.snapshot();
        if (current.phase != simulation::RunPhase::Running ||
            current.runId != token.runId || current.frame != token.frame)
            return effects;

        pendingPaint.reset();
        armWake(effects, now);
        return effects;
    }

    simulation::StartupSettings settings;
    simulation::Simulation simulation;
    simulation::FrameSchedule schedule;
    InputEngine inputEngine;
    Clock accumulated{0};
    std::optional<Clock> runningSince;
    std::optional<Clock> lastNow;
    std::uint64_t generation = 0;
    std::optional<CallbackToken> pendingWake;
    std::optional<CallbackToken> pendingPaint;
};

Session::Session(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
Session::Session(Session &&) noexcept = default;
Session &Session::operator=(Session &&) noexcept = default;
Session::~Session() = default;

SessionOpenResult Session::open(std::string_view bytes, bool readFailed)
{
    SessionOpenResult result;
    simulation::StartupParseResult parsed = simulation::parseStartup(bytes, readFailed);
    result.settings = parsed.settings;
    result.diagnostics = std::move(parsed.diagnostics);

    simulation::SimulationCreateResult created =
        simulation::Simulation::create(result.settings.simulation, 0.0);
    if (!created.simulation) {
        for (const simulation::SimulationDiagnostic &diagnostic : created.diagnostics)
            result.diagnostics.push_back({diagnostic.field, diagnostic.code});
        return result;
    }

    auto impl =
        std::make_unique<Impl>(result.settings, std::move(*created.simulation));
    result.session = Session(std::move(impl));
    return result;
}

SessionDispatchResult Session::dispatch(const SessionInput &input,
                                        std::chrono::nanoseconds monotonicNow)
{
    return impl_->dispatch(input, monotonicNow);
}

SessionEffects Session::wake(const CallbackToken &token,
                             std::chrono::nanoseconds monotonicNow)
{
    return impl_->wake(token, monotonicNow);
}

SessionEffects Session::painted(const CallbackToken &token,
                                std::chrono::nanoseconds monotonicNow)
{
    return impl_->painted(token, monotonicNow);
}

FrameView Session::view() const
{
    FrameView frameView;
    frameView.snapshot = impl_->simulation.snapshot();
    frameView.roles = simulation::classify(
        frameView.snapshot, impl_->settings.display.complementaryDisplay);
    const Camera &camera = impl_->inputEngine.camera();
    frameView.orientation = camera.orientation;
    frameView.log2Zoom = camera.log2Zoom;
    frameView.previewCount = impl_->settings.display.previewCount;
    frameView.complementaryDisplay = impl_->settings.display.complementaryDisplay;
    return frameView;
}

} // namespace chaos::interaction
