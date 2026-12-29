// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/values/snapshot.h"
#include "chaos/simulation/values/startup.h"
#include "interaction/input.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace chaos::interaction {

// Coherent observation of the session's simulation, roles, camera and
// presentation settings. The snapshot and classification are owned values.
struct FrameView
{
    simulation::Snapshot snapshot;
    simulation::Classification roles;
    Quaternion orientation;
    double log2Zoom = 0.0;
    int previewCount = 4;
    bool complementaryDisplay = false;
};

// Outcome of one semantic input:
// - Applied: the simulation accepted a command, or pointer/wheel changed the
//   view/zoom or requested a popup.
// - Unchanged: the input produced no observable effect; snapshot, revision,
//   camera view, schedule, pending tokens and effects stay untouched. Pointer
//   gesture-only tracking (for example a press with no camera or popup effect)
//   and zero/degenerate wheel or pointer input report Unchanged.
// - Rejected: invalid AV/resolution; reason carries the stable code and
//   effects are empty.
enum class SessionOutcome { Applied, Unchanged, Rejected };

enum class SessionInputKind { Pointer, Wheel, SetAv, SetResolution, Toggle, Stop };

// One semantic input in receipt order. Factories select the active field.
struct SessionInput
{
    SessionInputKind kind = SessionInputKind::Toggle;
    PointerInput pointer;
    WheelInput wheel;
    double av = 0.0;
    int resolution = 1;

    static SessionInput pointerInput(const PointerInput &value)
    {
        SessionInput input;
        input.kind = SessionInputKind::Pointer;
        input.pointer = value;
        return input;
    }

    static SessionInput wheelInput(const WheelInput &value)
    {
        SessionInput input;
        input.kind = SessionInputKind::Wheel;
        input.wheel = value;
        return input;
    }

    static SessionInput setAv(double value)
    {
        SessionInput input;
        input.kind = SessionInputKind::SetAv;
        input.av = value;
        return input;
    }

    static SessionInput setResolution(int level)
    {
        SessionInput input;
        input.kind = SessionInputKind::SetResolution;
        input.resolution = level;
        return input;
    }

    static SessionInput toggle()
    {
        SessionInput input;
        input.kind = SessionInputKind::Toggle;
        return input;
    }

    static SessionInput stop()
    {
        SessionInput input;
        input.kind = SessionInputKind::Stop;
        return input;
    }
};

// Acknowledgement token keyed by run, frame and scheduling generation. Kind
// distinguishes timer wakeups from Slowdown paint acknowledgements.
struct CallbackToken
{
    enum class Kind { Wake, Paint };

    std::uint64_t runId = 0;
    simulation::Frame frame = 0;
    std::uint64_t generation = 0;
    Kind kind = Kind::Wake;

    bool operator==(const CallbackToken &other) const
    {
        return runId == other.runId && frame == other.frame &&
               generation == other.generation && kind == other.kind;
    }

    bool operator!=(const CallbackToken &other) const { return !(*this == other); }
};

enum class TimerAction { None, Arm, Cancel };

// Effects to present after the session has committed its change.
// - deadline and wakeToken are meaningful only when timer == TimerAction::Arm;
//   for None/Cancel they are default/ignored.
// - wakeToken keys the armed timer callback; paintToken keys a Slowdown frame
//   paint acknowledgement.
// - A same-frame repaint (AV/N/pointer/wheel edit) while a Slowdown paint
//   acknowledgement is pending echoes that existing pending paintToken and
//   emits no timer action.
// - sourcePopupRequested/resolutionPopupRequested are popup-only effects and
//   do not imply requestRepaint.
struct SessionEffects
{
    bool requestRepaint = false;
    bool runStarted = false;
    bool phaseChanged = false;
    bool sourcePopupRequested = false;
    bool resolutionPopupRequested = false;
    TimerAction timer = TimerAction::None;
    std::chrono::nanoseconds deadline{0};
    std::optional<CallbackToken> wakeToken;
    std::optional<CallbackToken> paintToken;
};

struct SessionDispatchResult
{
    SessionOutcome outcome = SessionOutcome::Unchanged;
    std::uint64_t revision = 0;
    std::string reason;
    SessionEffects effects;
};

struct SessionOpenResult;

// Qt-free owner of one simulation, one frame schedule and the input engine.
// A moved-from Session is valid only for destruction or assignment.
struct Session
{
    Session(Session &&) noexcept;
    Session &operator=(Session &&) noexcept;
    ~Session();
    Session(const Session &) = delete;
    Session &operator=(const Session &) = delete;

    // Decodes startup bytes through parseStartup, creates one simulation with
    // initial AV 0 and one schedule. Read errors and invalid values return
    // fallback settings plus diagnostics and still produce a session; the
    // result omits session only if Simulation::create unexpectedly fails for
    // the decoded settings.
    static SessionOpenResult open(std::string_view bytes, bool readFailed = false);

    // Applies one semantic input synchronously at injected monotonic time.
    // Toggle maps Stopped/Held to Start, Running to Pause and Paused to
    // Resume; Stop stops any active run and is Unchanged when already
    // Stopped. SetAv/SetResolution apply simulation commands. Applied Start
    // and Stop also clear any in-flight pointer gesture.
    //
    // Pointer and wheel inputs are accepted in every run phase; they update
    // the camera view without changing the simulation revision or the timer.
    // Pointer/wheel report Applied only when they change the view/zoom or
    // request a popup; gesture-only tracking and zero/degenerate input report
    // Unchanged with empty effects. Rejected commands carry the stable reason
    // and emit no effects. Only simulation commands can change revision.
    //
    // Active elapsed time accrues only while Running: Pause retains the
    // fractional slot, Resume continues it, Stop/Start reset it and Held
    // freezes it. Wake and paint deadlines are absolute monotonic values; a
    // backward sample never lowers the monotonic high-water anchor.
    SessionDispatchResult dispatch(const SessionInput &input,
                                   std::chrono::nanoseconds monotonicNow);

    // Handles a timer wakeup or Slowdown paint acknowledgement at injected
    // monotonic time. Stale or repeated tokens return empty effects and change
    // nothing; a valid Slowdown paint acknowledgement arms the next wake.
    SessionEffects wake(const CallbackToken &token,
                        std::chrono::nanoseconds monotonicNow);
    SessionEffects painted(const CallbackToken &token,
                           std::chrono::nanoseconds monotonicNow);

    // Coherent read of the current snapshot, roles, camera and display
    // settings.
    FrameView view() const;

private:
    struct Impl;
    explicit Session(std::unique_ptr<Impl> impl);

    std::unique_ptr<Impl> impl_;
};

// Result of Session::open.
// - session: the usable session, absent only if simulation creation failed.
// - diagnostics: ordered parse and simulation-creation diagnostics.
// - settings: validated startup settings, with documented fallbacks for read
//   errors or invalid values; always usable for the returned session.
struct SessionOpenResult
{
    std::optional<Session> session;
    std::vector<simulation::StartupDiagnostic> diagnostics;
    simulation::StartupSettings settings;
};

} // namespace chaos::interaction
