// Created by GPT-6.3 Astra.
#include "emission.h"
#include "colors.h"
#include "chaos/simulation/roles.h"
#include "chaos/simulation/startup.h"
#include "space-view.h"
#include "gui/session-driver.h"

#include <QFile>

#include <algorithm>
#include <string_view>

using namespace std::chrono;

SimulationGeometry simulationGeometry(qint64 frame, double av, int resolution)
{
    return chaos::simulation::simulationGeometry(
        static_cast<chaos::simulation::Frame>(frame), av, resolution);
}

ImpulseRendering impulseRendering(const WaveGeometry &wave, bool alternatingEnabled, int chosenColorIndex,
                                  bool complementaryDisplayEnabled)
{
    switch (chaos::simulation::shellRole(wave, alternatingEnabled, complementaryDisplayEnabled)) {
    case chaos::simulation::ShellRole::Chosen:
        return {true, Colors::chosenColor(chosenColorIndex)};
    case chaos::simulation::ShellRole::Paired:
        return {true, Colors::complementaryColor(chosenColorIndex)};
    case chaos::simulation::ShellRole::Hidden:
        return {};
    }
    return {};
}

QColor sourceColor(qint64 frame, bool alternatingEnabled, int chosenColorIndex)
{
    const auto role = chaos::simulation::sourceRole(
        static_cast<chaos::simulation::Frame>(frame), alternatingEnabled);
    return role == chaos::simulation::SourceRole::Chosen
        ? Colors::chosenColor(chosenColorIndex)
        : Colors::complementaryColor(chosenColorIndex);
}

namespace {
chaos::simulation::StartupParseResult readStartupFile(const QString &path)
{
    QFile file(path);
    QByteArray bytes;
    bool readFailed = !file.open(QIODevice::ReadOnly | QIODevice::Text);
    if (!readFailed) {
        bytes = file.readAll();
        readFailed = file.error() != QFile::NoError;
    }
    return chaos::simulation::parseStartup(
        std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())), readFailed);
}
} // namespace

FrameHandling readFrameHandling(const QString &path)
{
    return readStartupFile(path).settings.frameHandling;
}

int readPreviewCount(const QString &path)
{
    return readStartupFile(path).settings.display.previewCount;
}

int readResolution(const QString &path)
{
    return readStartupFile(path).settings.simulation.resolution;
}

bool readAlternatingSettings(const QString &path)
{
    return readStartupFile(path).settings.simulation.alternatingExistence;
}

bool readComplementaryDisplay(const QString &path)
{
    return readStartupFile(path).settings.display.complementaryDisplay;
}

void FrameSchedule::advance(nanoseconds elapsed)
{
    if (frame_ == finalFrame)
        return;
    const chaos::simulation::Frame due = schedule_.due(
        static_cast<chaos::simulation::Frame>(frame_), elapsed);
    frame_ = std::min<qint64>(finalFrame, frame_ + static_cast<qint64>(due));
}

EmissionClock::EmissionClock(SpaceView &view, FrameHandling handling)
    : view_(view), handling_(handling), frames_(handling)
{
    timer_.setParent(this);
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setSingleShot(true);
    timer_.callOnTimeout(this, [this] {
        if (phase_ != RunPhase::Running)
            return;
        frames_.advance(elapsedSinceStart());
        view_.setSimulationFrame(frames_.frame());
        if (frames_.frame() == finalFrame) {
            hold();
            view_.repaint();
            return;
        }
        if (handling_ == FrameHandling::Drop) {
            view_.repaint();
            schedule();
        }
    });
    QObject::connect(this, &EmissionClock::runStarted, &view, [&view] {
        view.closeSourcePopup();
        view.closeResolutionPopup();
    });

    if (handling == FrameHandling::Slowdown) {
        // Wait for frame zero too. Extra paints while waiting cannot restart the timer.
        QObject::connect(&view, &SpaceView::framePainted, this, [this] {
            if (phase_ == RunPhase::Running && !timer_.isActive())
                schedule();
        });
    }
    view.setSimulationFrame(0);
}

EmissionClock::EmissionClock(SpaceView &view, FrameHandling handling,
                             chaos::interaction::Session session)
    : view_(view), handling_(handling), frames_(handling)
{
    sessionDriver_ = std::make_unique<SessionDriver>(
        std::move(session), [this](const auto &frame, const auto &effects) {
            const bool popupEffects =
                effects.sourcePopupRequested || effects.resolutionPopupRequested;
            if (!effects.requestRepaint && !effects.phaseChanged && !effects.runStarted &&
                !popupEffects)
                return;
            view_.presentSessionView(frame, effects);
            phase_ = frame.snapshot.phase;
            if (effects.runStarted)
                emit runStarted();
            if (effects.phaseChanged)
                emit phaseChanged(phase_);
        });
    view_.attachSession(sessionDriver_.get());
}

std::unique_ptr<EmissionClock> EmissionClock::open(SpaceView &view, std::string_view bytes,
                                                   bool readFailed)
{
    auto opened = chaos::interaction::Session::open(bytes, readFailed);
    if (!opened.session)
        return {};
    return std::make_unique<EmissionClock>(view, opened.settings.frameHandling,
                                           std::move(*opened.session));
}

EmissionClock::~EmissionClock()
{
    if (sessionDriver_)
        view_.attachSession(nullptr);
}

std::chrono::nanoseconds EmissionClock::elapsedSinceStart() const
{
    return accumulated_ + std::chrono::nanoseconds(elapsed_.nsecsElapsed());
}

void EmissionClock::toggle()
{
    if (sessionDriver_) {
        sessionDriver_->toggle();
        return;
    }
    switch (phase_) {
    case RunPhase::Stopped:
        start();
        break;
    case RunPhase::Running:
        pause();
        break;
    case RunPhase::Paused:
        resume();
        break;
    case RunPhase::Held:
        start();
        break;
    }
}

void EmissionClock::start()
{
    timer_.stop();
    frames_ = FrameSchedule(handling_);
    accumulated_ = 0ns;
    elapsed_.restart();
    phase_ = RunPhase::Running;
    view_.setSimulationFrame(0);
    emit runStarted();
    emit phaseChanged(phase_);
    if (handling_ == FrameHandling::Drop)
        schedule();
}

void EmissionClock::pause()
{
    if (phase_ != RunPhase::Running)
        return;
    timer_.stop();
    accumulated_ += std::chrono::nanoseconds(elapsed_.nsecsElapsed());
    phase_ = RunPhase::Paused;
    emit phaseChanged(phase_);
}

void EmissionClock::resume()
{
    if (phase_ != RunPhase::Paused)
        return;
    elapsed_.restart();
    phase_ = RunPhase::Running;
    emit phaseChanged(phase_);
    if (handling_ == FrameHandling::Drop)
        schedule();
}

void EmissionClock::hold()
{
    if (phase_ != RunPhase::Running)
        return;
    timer_.stop();
    elapsed_.invalidate();
    phase_ = RunPhase::Held;
    emit phaseChanged(phase_);
}

void EmissionClock::stop()
{
    if (sessionDriver_) {
        sessionDriver_->stop();
        return;
    }
    reset();
}

void EmissionClock::reset()
{
    timer_.stop();
    const RunPhase previous = phase_;
    phase_ = RunPhase::Stopped;
    elapsed_.invalidate();
    accumulated_ = 0ns;
    frames_ = FrameSchedule(handling_);
    view_.setSimulationFrame(0);
    if (previous != RunPhase::Stopped)
        emit phaseChanged(phase_);
}

void EmissionClock::schedule()
{
    if (phase_ != RunPhase::Running)
        return;
    timer_.setInterval(std::max(0ns, frames_.nextDeadline() - elapsedSinceStart()));
    timer_.start();
}
