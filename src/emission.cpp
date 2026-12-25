// Created by GPT-6.3 Astra.
#include "emission.h"
#include "space-view.h"

#include <QFile>
#include <QRegularExpression>

#include <algorithm>

using namespace std::chrono;
using FrameDuration = duration<qint64, std::ratio<1, framesPerSecond>>;

SimulationGeometry simulationGeometry(qint64 frame, double av)
{
    const qint64 bounded = std::clamp<qint64>(frame, 0, finalFrame);
    const double time = double(bounded) / framesPerSecond;
    SimulationGeometry geometry;
    geometry.sourceX = av * time;
    const qint64 emitted = bounded / framesPerSecond;
    geometry.waves.reserve(static_cast<std::size_t>(emitted));
    for (qint64 emission = 0; emission <= emitted; ++emission) {
        const double radius = time - double(emission);
        if (radius <= 0.0)
            continue;
        geometry.waves.push_back({emission, av * double(emission), radius});
    }
    return geometry;
}

FrameHandling readFrameHandling(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return FrameHandling::Drop;

    bool found = false;
    while (!file.atEnd()) {
        const auto line = file.readLine().split('#').first().trimmed();
        if (line.isEmpty())
            continue;
        const auto parts = line.split('=');
        if (parts.size() != 2)
            continue;
        const auto key = parts.first().trimmed();
        if (key != "frame_handling" && key != "\"frame_handling\"" && key != "'frame_handling'")
            continue;
        if (found)
            return FrameHandling::Drop;
        const auto value = parts.last().trimmed();
        if (value != "\"slowdown\"" && value != "'slowdown'")
            return FrameHandling::Drop;
        found = true;
    }
    return found && file.error() == QFile::NoError ? FrameHandling::Slowdown : FrameHandling::Drop;
}

int readPreviewCount(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return 4;
    bool found = false;
    int count = 4;
    while (!file.atEnd()) {
        const auto parts = file.readLine().split('#').first().trimmed().split('=');
        if (parts.size() != 2)
            continue;
        const auto key = parts.first().trimmed();
        if (key != "preview_count" && key != "\"preview_count\"" && key != "'preview_count'")
            continue;
        if (found)
            return 4;
        found = true;
        const QString value = QString::fromUtf8(parts.last().trimmed());
        static const QRegularExpression integer(QStringLiteral("^[+-]?(?:0|[1-9][0-9]*)$"));
        bool ok = false;
        count = value.toInt(&ok);
        if (!ok || !integer.match(value).hasMatch() || count < 3 || count > 5)
            return 4;
    }
    return file.error() == QFile::NoError ? count : 4;
}

nanoseconds FrameSchedule::nextDeadline() const
{
    return ceil<nanoseconds>(FrameDuration(nextSlot_));
}

void FrameSchedule::advance(nanoseconds elapsed)
{
    if (frame_ == finalFrame)
        return;
    const auto slot = floor<FrameDuration>(elapsed).count();
    if (slot < nextSlot_)
        return;

    frame_ = std::min(finalFrame, handling_ == FrameHandling::Drop ? slot : frame_ + 1);
    // Keep the 60 Hz phase without accumulating a backlog of missed deadlines.
    nextSlot_ = slot + 1;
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
    QObject::connect(this, &EmissionClock::runStarted, &view, [&view] { view.closeSourcePopup(); });

    if (handling == FrameHandling::Slowdown) {
        // Wait for frame zero too. Extra paints while waiting cannot restart the timer.
        QObject::connect(&view, &SpaceView::framePainted, this, [this] {
            if (phase_ == RunPhase::Running && !timer_.isActive())
                schedule();
        });
    }
    view.setSimulationFrame(0);
}

std::chrono::nanoseconds EmissionClock::elapsedSinceStart() const
{
    return accumulated_ + std::chrono::nanoseconds(elapsed_.nsecsElapsed());
}

void EmissionClock::toggle()
{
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
