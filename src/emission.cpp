// Created by GPT-6.3 Astra.
#include "emission.h"
#include "colors.h"
#include "space-view.h"

#include <QFile>
#include <QRegularExpression>

#include <algorithm>

using namespace std::chrono;
using FrameDuration = duration<qint64, std::ratio<1, framesPerSecond>>;

SimulationGeometry simulationGeometry(qint64 frame, double av, int resolution)
{
    const qint64 bounded = std::clamp<qint64>(frame, 0, finalFrame);
    const int level = resolution >= 1 ? resolution : 1;
    const double time = double(bounded) / framesPerSecond;
    SimulationGeometry geometry;
    geometry.sourceX = av * time;
    const qint64 emitted = (qint64(level) * bounded + framesPerSecond - 1) / framesPerSecond;
    geometry.waves.reserve(static_cast<std::size_t>(emitted));
    for (qint64 emission = 0; emission < emitted; ++emission) {
        const double emissionTime = double(emission) / double(level);
        const double radius = time - emissionTime;
        if (radius <= 0.0)
            continue;
        geometry.waves.push_back({emission, av * emissionTime, radius, level, emissionTime});
    }
    return geometry;
}

ImpulseRendering impulseRendering(const WaveGeometry &wave, bool alternatingEnabled, int chosenColorIndex,
                                  bool complementaryDisplayEnabled)
{
    const int level = wave.resolution >= 1 ? wave.resolution : 1;
    const qint64 impulse = wave.emission / level;
    const bool visibleImpulse = impulse % 2 == 0;
    if (!alternatingEnabled)
        return {true, Colors::chosenColor(chosenColorIndex)};
    if (complementaryDisplayEnabled)
        return {true, visibleImpulse ? Colors::chosenColor(chosenColorIndex)
                                     : Colors::complementaryColor(chosenColorIndex)};
    const bool sharedBoundary = wave.emission % level == 0;
    if (!visibleImpulse && !sharedBoundary)
        return {};
    // Complementary display is disabled: every rendered sphere uses the chosen color.
    return {true, Colors::chosenColor(chosenColorIndex)};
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

int readResolution(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return 1;
    bool found = false;
    int resolution = 1;
    while (!file.atEnd()) {
        const auto line = file.readLine().split('#').first().trimmed();
        if (line.isEmpty())
            continue;
        const auto parts = line.split('=');
        if (parts.size() != 2)
            continue;
        const auto key = parts.first().trimmed();
        if (key != "resolution" && key != "\"resolution\"" && key != "'resolution'")
            continue;
        if (found)
            return 1;
        found = true;
        const QString value = QString::fromUtf8(parts.last().trimmed());
        static const QRegularExpression integer(QStringLiteral("^[+-]?(?:0|[1-9][0-9]*)$"));
        bool ok = false;
        resolution = value.toInt(&ok);
        if (!ok || !integer.match(value).hasMatch() ||
            (resolution != 2 && resolution != 5 && resolution != 10))
            return 1;
    }
    return file.error() == QFile::NoError ? resolution : 1;
}

bool readAlternatingSettings(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    bool foundAlternating = false;
    bool foundVisible = false;
    bool foundImperceptible = false;
    static const QRegularExpression integer(QStringLiteral("^[+-]?(?:0|[1-9][0-9]*)$"));
    while (!file.atEnd()) {
        const auto line = file.readLine().split('#').first().trimmed();
        if (line.isEmpty())
            continue;
        const auto parts = line.split('=');
        if (parts.size() != 2)
            continue;
        const auto key = parts.first().trimmed();
        const QString value = QString::fromUtf8(parts.last().trimmed());
        if (key == "alternating_existence" || key == "\"alternating_existence\"" ||
            key == "'alternating_existence'") {
            if (foundAlternating || value != "true")
                return false;
            foundAlternating = true;
        } else if (key == "visible_phase_duration" || key == "\"visible_phase_duration\"" ||
                   key == "'visible_phase_duration'") {
            bool ok = false;
            const int duration = value.toInt(&ok);
            if (foundVisible || !ok || !integer.match(value).hasMatch() || duration != 1)
                return false;
            foundVisible = true;
        } else if (key == "imperceptible_phase_duration" ||
                   key == "\"imperceptible_phase_duration\"" ||
                   key == "'imperceptible_phase_duration'") {
            bool ok = false;
            const int duration = value.toInt(&ok);
            if (foundImperceptible || !ok || !integer.match(value).hasMatch() || duration != 1)
                return false;
            foundImperceptible = true;
        }
    }
    return foundAlternating && foundVisible && foundImperceptible &&
           file.error() == QFile::NoError;
}

bool readComplementaryDisplay(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    bool found = false;
    bool enabled = false;
    while (!file.atEnd()) {
        const auto line = file.readLine().split('#').first().trimmed();
        if (line.isEmpty())
            continue;
        const auto parts = line.split('=');
        if (parts.size() != 2)
            continue;
        const auto key = parts.first().trimmed();
        if (key != "complementary_display" && key != "\"complementary_display\"" &&
            key != "'complementary_display'")
            continue;
        if (found)
            return false;
        found = true;
        const QString value = QString::fromUtf8(parts.last().trimmed());
        enabled = value == "true";
    }
    return found && enabled && file.error() == QFile::NoError;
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
