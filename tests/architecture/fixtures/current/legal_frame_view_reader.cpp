// Live P3 facade reader: a real linked CMake consumer that includes only
// chaos/interaction/session.h plus standard headers, is built through the
// chaos-interaction target usage requirements, and exercises Session::open,
// startup diagnostics/settings, FrameView, retained-copy independence and all
// public session result/effect/token/input factory types.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace chaos::interaction;
using Clock = std::chrono::nanoseconds;

static_assert(std::is_same_v<Frame, std::int64_t>, "Frame must stay signed 64-bit");
static_assert(framesPerSecond == 60, "framesPerSecond must stay 60");
static_assert(finalFrame == 600, "finalFrame must stay 600");
static_assert(std::is_same_v<decltype(WaveGeometry::emission), Frame>);
static_assert(std::is_same_v<decltype(WaveGeometry::centerX), double>);
static_assert(std::is_same_v<decltype(WaveGeometry::radius), double>);
static_assert(std::is_same_v<decltype(WaveGeometry::resolution), int>);
static_assert(std::is_same_v<decltype(WaveGeometry::emissionTime), double>);
static_assert(static_cast<int>(SourceRole::Chosen) == 0);
static_assert(static_cast<int>(SourceRole::Paired) == 1);
static_assert(static_cast<int>(ShellRole::Chosen) == 0);
static_assert(static_cast<int>(ShellRole::Paired) == 1);
static_assert(static_cast<int>(ShellRole::Hidden) == 2);
static_assert(static_cast<int>(RunPhase::Stopped) == 0);
static_assert(static_cast<int>(RunPhase::Running) == 1);
static_assert(static_cast<int>(RunPhase::Paused) == 2);
static_assert(static_cast<int>(RunPhase::Held) == 3);
static_assert(static_cast<int>(SourcePhase::Visible) == 0);
static_assert(static_cast<int>(SourcePhase::Complementary) == 1);
static_assert(std::is_same_v<decltype(Snapshot::frame), Frame>);
static_assert(std::is_same_v<decltype(Snapshot::phase), RunPhase>);
static_assert(std::is_same_v<decltype(Snapshot::sourcePhase), SourcePhase>);
static_assert(std::is_same_v<decltype(Snapshot::waves), std::vector<WaveGeometry>>);
static_assert(std::is_same_v<decltype(Classification::source), SourceRole>);
static_assert(std::is_same_v<decltype(Classification::shells), std::vector<ShellRole>>);
static_assert(static_cast<int>(FrameHandling::Drop) == 0);
static_assert(static_cast<int>(FrameHandling::Slowdown) == 1);
static_assert(std::is_same_v<decltype(SimulationConfig::resolution), int>);
static_assert(std::is_same_v<decltype(SimulationConfig::alternatingExistence), bool>);
static_assert(std::is_same_v<decltype(DisplaySettings::previewCount), int>);
static_assert(std::is_same_v<decltype(DisplaySettings::complementaryDisplay), bool>);
static_assert(std::is_same_v<decltype(StartupSettings::simulation), SimulationConfig>);
static_assert(std::is_same_v<decltype(StartupSettings::frameHandling), FrameHandling>);
static_assert(std::is_same_v<decltype(StartupSettings::display), DisplaySettings>);
static_assert(std::is_same_v<decltype(StartupDiagnostic::field), std::string>);
static_assert(std::is_same_v<decltype(StartupDiagnostic::code), std::string>);

static_assert(std::is_same_v<decltype(FrameView::snapshot), Snapshot>);
static_assert(std::is_same_v<decltype(FrameView::roles), Classification>);
static_assert(std::is_same_v<decltype(FrameView::orientation), Quaternion>);
static_assert(std::is_same_v<decltype(FrameView::log2Zoom), double>);
static_assert(std::is_same_v<decltype(FrameView::previewCount), int>);
static_assert(std::is_same_v<decltype(FrameView::complementaryDisplay), bool>);

using OpenResult = SessionOpenResult;
static_assert(std::is_same_v<decltype(std::declval<OpenResult &>().session),
                             std::optional<Session>>);
static_assert(std::is_same_v<decltype(std::declval<OpenResult &>().diagnostics),
                             std::vector<StartupDiagnostic>>);
static_assert(std::is_same_v<decltype(std::declval<OpenResult &>().settings),
                             StartupSettings>);
static_assert(std::is_same_v<decltype(std::declval<SessionDispatchResult &>().outcome),
                             SessionOutcome>);
static_assert(std::is_same_v<decltype(std::declval<SessionDispatchResult &>().revision),
                             std::uint64_t>);
static_assert(std::is_same_v<decltype(std::declval<SessionDispatchResult &>().reason),
                             std::string>);
static_assert(std::is_same_v<decltype(std::declval<SessionDispatchResult &>().effects),
                             SessionEffects>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().requestRepaint), bool>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().runStarted), bool>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().phaseChanged), bool>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().sourcePopupRequested), bool>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().resolutionPopupRequested), bool>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().timer), TimerAction>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().deadline), Clock>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().wakeToken),
                             std::optional<CallbackToken>>);
static_assert(std::is_same_v<decltype(std::declval<SessionEffects &>().paintToken),
                             std::optional<CallbackToken>>);
static_assert(std::is_same_v<decltype(CallbackToken::frame), Frame>);

namespace {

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
    return sameSnapshot(left.snapshot, right.snapshot) &&
           left.roles.source == right.roles.source &&
           left.roles.shells == right.roles.shells &&
           left.orientation.w == right.orientation.w &&
           left.orientation.x == right.orientation.x &&
           left.orientation.y == right.orientation.y &&
           left.orientation.z == right.orientation.z &&
           left.log2Zoom == right.log2Zoom &&
           left.previewCount == right.previewCount &&
           left.complementaryDisplay == right.complementaryDisplay;
}

} // namespace

int runChecks()
{
    const Clock t0{0};
    const std::string_view dropBytes =
        "frame_handling = \"drop\"\n"
        "preview_count = 3\n"
        "resolution = 2\n"
        "alternating_existence = true\n"
        "visible_phase_duration = 1\n"
        "imperceptible_phase_duration = 1\n"
        "complementary_display = true\n";
    SessionOpenResult opened = Session::open(dropBytes);
    if (!opened.session || !opened.diagnostics.empty())
        return 1;
    if (opened.settings.frameHandling != FrameHandling::Drop ||
        opened.settings.display.previewCount != 3 ||
        !opened.settings.display.complementaryDisplay ||
        opened.settings.simulation.resolution != 2 ||
        !opened.settings.simulation.alternatingExistence)
        return 2;

    const SessionOpenResult readError = Session::open("resolution = 2\n", true);
    if (!readError.session || readError.diagnostics.size() != 1 ||
        readError.diagnostics[0].field != "startup" ||
        readError.diagnostics[0].code != "read-error" ||
        readError.settings.simulation.resolution != 1 ||
        readError.settings.frameHandling != FrameHandling::Drop ||
        readError.settings.display.previewCount != 4 ||
        readError.settings.display.complementaryDisplay)
        return 3;

    const SessionOpenResult invalid = Session::open(
        "preview_count = 2\n"
        "resolution = 3\n"
        "alternating_existence = true\n"
        "visible_phase_duration = 1\n"
        "imperceptible_phase_duration = 1\n");
    if (!invalid.session || invalid.diagnostics.size() != 2 ||
        invalid.settings.display.previewCount != 4 ||
        invalid.settings.simulation.resolution != 1)
        return 4;
    bool previewInvalid = false;
    bool resolutionInvalid = false;
    for (const StartupDiagnostic &diagnostic : invalid.diagnostics) {
        if (diagnostic.field == "preview_count" && diagnostic.code == "invalid-value")
            previewInvalid = true;
        if (diagnostic.field == "resolution" && diagnostic.code == "invalid-value")
            resolutionInvalid = true;
    }
    if (!previewInvalid || !resolutionInvalid)
        return 5;

    const PointerButton bothButtons = PointerButton::Left | PointerButton::Right;
    if ((bothButtons & PointerButton::Left) == PointerButton::None ||
        !hasButton(bothButtons, PointerButton::Right))
        return 6;

    Session &session = *opened.session;
    const FrameView initial = session.view();
    if (initial.snapshot.runId != 0 || initial.snapshot.revision != 0 ||
        initial.snapshot.phase != RunPhase::Stopped || initial.snapshot.frame != 0 ||
        initial.snapshot.av != 0.0 || initial.snapshot.resolution != 2 ||
        !initial.snapshot.alternating ||
        initial.snapshot.sourcePhase != SourcePhase::Visible ||
        initial.snapshot.sourceX != 0.0 || !initial.snapshot.waves.empty() ||
        initial.roles.source != SourceRole::Chosen || !initial.roles.shells.empty() ||
        initial.orientation.w != 1.0 || initial.orientation.x != 0.0 ||
        initial.orientation.y != 0.0 || initial.orientation.z != 0.0 ||
        initial.log2Zoom != 0.0 || initial.previewCount != 3 ||
        !initial.complementaryDisplay)
        return 7;

    FrameView retained = initial;
    FrameView edited = retained;
    edited.snapshot.runId = 91;
    edited.snapshot.revision = 92;
    edited.snapshot.phase = RunPhase::Held;
    edited.snapshot.frame = 599;
    edited.snapshot.av = 2.5;
    edited.snapshot.resolution = 10;
    edited.snapshot.alternating = false;
    edited.snapshot.sourcePhase = SourcePhase::Complementary;
    edited.snapshot.sourceX = 42.0;
    edited.snapshot.waves.push_back(WaveGeometry{3, 9.0, 0.5, 10, 0.7});
    edited.roles.source = SourceRole::Paired;
    edited.roles.shells.push_back(ShellRole::Hidden);
    edited.orientation = Quaternion{0.0, 1.0, 0.0, 0.0};
    edited.log2Zoom = 2.5;
    edited.previewCount = 5;
    edited.complementaryDisplay = false;
    if (sameView(edited, retained) || !sameView(retained, initial) ||
        !sameView(session.view(), initial))
        return 8;

    const SessionInput pointerFactory = SessionInput::pointerInput(PointerInput{});
    const SessionInput wheelFactory = SessionInput::wheelInput(WheelInput{});
    const SessionInput avFactory = SessionInput::setAv(0.5);
    const SessionInput resolutionFactory = SessionInput::setResolution(5);
    const SessionInput toggleFactory = SessionInput::toggle();
    const SessionInput stopFactory = SessionInput::stop();
    if (pointerFactory.kind != SessionInputKind::Pointer ||
        wheelFactory.kind != SessionInputKind::Wheel ||
        avFactory.kind != SessionInputKind::SetAv ||
        resolutionFactory.kind != SessionInputKind::SetResolution ||
        toggleFactory.kind != SessionInputKind::Toggle ||
        stopFactory.kind != SessionInputKind::Stop)
        return 9;

    const SessionDispatchResult rejected = session.dispatch(SessionInput::setAv(-1.0), t0);
    if (rejected.outcome != SessionOutcome::Rejected || rejected.reason.empty() ||
        rejected.effects.requestRepaint || rejected.effects.runStarted ||
        rejected.effects.phaseChanged || rejected.effects.sourcePopupRequested ||
        rejected.effects.resolutionPopupRequested ||
        rejected.effects.timer != TimerAction::None ||
        rejected.effects.deadline != Clock::zero() ||
        rejected.effects.wakeToken || rejected.effects.paintToken)
        return 10;
    const SessionDispatchResult unchanged = session.dispatch(SessionInput::stop(), t0);
    if (unchanged.outcome != SessionOutcome::Unchanged || !sameView(session.view(), initial))
        return 11;

    const SessionDispatchResult setAv = session.dispatch(SessionInput::setAv(0.5), t0);
    if (setAv.outcome != SessionOutcome::Applied || setAv.revision != 1 ||
        !setAv.effects.requestRepaint || setAv.effects.runStarted ||
        setAv.effects.phaseChanged || setAv.effects.timer != TimerAction::None)
        return 12;
    const SessionDispatchResult setResolution =
        session.dispatch(SessionInput::setResolution(5), t0);
    if (setResolution.outcome != SessionOutcome::Applied ||
        setResolution.revision != 2 || !setResolution.effects.requestRepaint)
        return 13;
    const FrameView afterEdits = session.view();
    if (afterEdits.snapshot.av != 0.5 || afterEdits.snapshot.resolution != 5 ||
        afterEdits.snapshot.revision != 2 || sameView(afterEdits, initial) ||
        !sameView(retained, initial))
        return 14;

    const SessionDispatchResult press = session.dispatch(
        SessionInput::pointerInput(PointerInput{
            PointerAction::Press, PointerButton::Left, PointerButton::Left,
            100.0, 100.0, HitTarget::Scene, 10.0}), t0);
    if (press.outcome != SessionOutcome::Unchanged ||
        press.revision != setResolution.revision || press.effects.requestRepaint ||
        press.effects.sourcePopupRequested || press.effects.resolutionPopupRequested)
        return 15;
    const SessionDispatchResult orbit = session.dispatch(
        SessionInput::pointerInput(PointerInput{
            PointerAction::Move, PointerButton::None, PointerButton::Left,
            130.0, 100.0, HitTarget::Scene, 10.0}), t0);
    if (orbit.outcome != SessionOutcome::Applied ||
        orbit.revision != afterEdits.snapshot.revision || !orbit.effects.requestRepaint ||
        orbit.effects.sourcePopupRequested || orbit.effects.resolutionPopupRequested)
        return 16;
    const SessionDispatchResult resolutionPopup = session.dispatch(
        SessionInput::pointerInput(PointerInput{
            PointerAction::Press, PointerButton::Right, PointerButton::Right,
            10.0, 10.0, HitTarget::Scene, 10.0}), t0);
    if (resolutionPopup.outcome != SessionOutcome::Applied ||
        !resolutionPopup.effects.resolutionPopupRequested ||
        resolutionPopup.effects.requestRepaint)
        return 17;
    const SessionDispatchResult sourcePress = session.dispatch(
        SessionInput::pointerInput(PointerInput{
            PointerAction::Press, PointerButton::Left, PointerButton::Left,
            200.0, 200.0, HitTarget::Source, 10.0}), t0);
    if (sourcePress.outcome != SessionOutcome::Unchanged)
        return 18;
    const SessionDispatchResult sourceClick = session.dispatch(
        SessionInput::pointerInput(PointerInput{
            PointerAction::Release, PointerButton::Left, PointerButton::None,
            200.0, 200.0, HitTarget::Source, 10.0}), t0);
    if (sourceClick.outcome != SessionOutcome::Applied ||
        !sourceClick.effects.sourcePopupRequested ||
        sourceClick.effects.requestRepaint)
        return 19;
    const SessionDispatchResult cancel = session.dispatch(
        SessionInput::pointerInput(PointerInput{
            PointerAction::Cancel, PointerButton::None, PointerButton::None,
            0.0, 0.0, HitTarget::Overlay, 10.0}), t0);
    if (cancel.outcome != SessionOutcome::Unchanged)
        return 20;
    const SessionDispatchResult wheel = session.dispatch(
        SessionInput::wheelInput(WheelInput{0.0, 480.0, 0.0, 0.0}), t0);
    if (wheel.outcome != SessionOutcome::Applied ||
        wheel.revision != afterEdits.snapshot.revision ||
        !wheel.effects.requestRepaint || session.view().log2Zoom != 0.5 ||
        !sameView(retained, initial) || edited.log2Zoom != 2.5)
        return 21;

    const SessionDispatchResult start = session.dispatch(SessionInput::toggle(), t0);
    if (start.outcome != SessionOutcome::Applied || start.revision != 3 ||
        !start.effects.requestRepaint || !start.effects.runStarted ||
        !start.effects.phaseChanged || start.effects.timer != TimerAction::Arm ||
        !start.effects.wakeToken || start.effects.deadline <= t0 ||
        start.effects.paintToken)
        return 22;
    const CallbackToken wakeToken = *start.effects.wakeToken;
    if (wakeToken.kind != CallbackToken::Kind::Wake || wakeToken.runId != 1 ||
        wakeToken.frame != 0 || wakeToken.generation == 0 ||
        !(wakeToken == wakeToken) || wakeToken == CallbackToken{})
        return 23;
    CallbackToken otherToken = wakeToken;
    otherToken.generation += 1;
    if (otherToken == wakeToken || !(otherToken != wakeToken))
        return 24;
    const SessionEffects wakeEffects = session.wake(wakeToken, start.effects.deadline);
    if (!wakeEffects.requestRepaint || wakeEffects.timer != TimerAction::Arm ||
        !wakeEffects.wakeToken || *wakeEffects.wakeToken == wakeToken ||
        session.view().snapshot.frame != 1)
        return 25;
    const SessionEffects staleWake = session.wake(wakeToken, start.effects.deadline);
    if (staleWake.requestRepaint || staleWake.runStarted || staleWake.phaseChanged ||
        staleWake.sourcePopupRequested || staleWake.resolutionPopupRequested ||
        staleWake.timer != TimerAction::None ||
        staleWake.deadline != Clock::zero() || staleWake.wakeToken ||
        staleWake.paintToken)
        return 26;

    const SessionDispatchResult pause =
        session.dispatch(SessionInput::toggle(), start.effects.deadline);
    if (pause.outcome != SessionOutcome::Applied || !pause.effects.phaseChanged ||
        pause.effects.timer != TimerAction::Cancel)
        return 27;
    const SessionDispatchResult resume =
        session.dispatch(SessionInput::toggle(), start.effects.deadline);
    if (resume.outcome != SessionOutcome::Applied ||
        resume.effects.timer != TimerAction::Arm || !resume.effects.wakeToken)
        return 28;
    const SessionDispatchResult stop =
        session.dispatch(SessionInput::stop(), start.effects.deadline);
    if (stop.outcome != SessionOutcome::Applied || !stop.effects.phaseChanged ||
        stop.effects.runStarted || stop.effects.timer != TimerAction::Cancel ||
        session.view().snapshot.phase != RunPhase::Stopped ||
        session.view().snapshot.frame != 0 || !sameView(retained, initial))
        return 29;

    SessionOpenResult slowOpened = Session::open(
        "frame_handling = \"slowdown\"\npreview_count = 4\nresolution = 2\n");
    if (!slowOpened.session)
        return 30;
    const SessionDispatchResult slowStart =
        slowOpened.session->dispatch(SessionInput::toggle(), t0);
    if (slowStart.outcome != SessionOutcome::Applied ||
        slowStart.effects.timer != TimerAction::None ||
        !slowStart.effects.paintToken || slowStart.effects.wakeToken)
        return 31;
    const CallbackToken paintToken = *slowStart.effects.paintToken;
    if (paintToken.kind != CallbackToken::Kind::Paint)
        return 32;
    const SessionEffects painted =
        slowOpened.session->painted(paintToken, t0);
    if (painted.timer != TimerAction::Arm || !painted.wakeToken)
        return 33;
    const SessionEffects repeatedPaint =
        slowOpened.session->painted(paintToken, t0);
    if (repeatedPaint.timer != TimerAction::None || repeatedPaint.wakeToken ||
        repeatedPaint.paintToken || repeatedPaint.requestRepaint)
        return 34;

    return 0;
}

int main()
{
    const int code = runChecks();
    if (code != 0)
        std::cerr << "legal_frame_view_reader check failed with code " << code << '\n';
    return code;
}
