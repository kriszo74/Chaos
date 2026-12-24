// Created by GPT-6.3 Astra.
#include "emission.h"
#include "space-view.h"

#include <QFile>
#include <QRegularExpression>

#include <algorithm>

using namespace std::chrono;
using FrameDuration = duration<qint64, std::ratio<1, framesPerSecond>>;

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
        if (!running_)
            return;
        frames_.advance(elapsed_.durationElapsed());
        view_.setSimulationFrame(frames_.frame());
        if (frames_.frame() == finalFrame) {
            running_ = false;
            emit runningChanged(false);
        }
        if (handling_ == FrameHandling::Drop) {
            view_.repaint();
            schedule();
        }
    });

    if (handling == FrameHandling::Slowdown) {
        // Wait for frame zero too. Extra paints while waiting cannot restart the timer.
        QObject::connect(&view, &SpaceView::framePainted, this, [this] {
            if (running_ && !timer_.isActive())
                schedule();
        });
    }
    view.setSimulationFrame(0);
}

void EmissionClock::play()
{
    if (running_)
        return;
    timer_.stop();
    frames_ = FrameSchedule(handling_);
    elapsed_.restart();
    running_ = true;
    view_.setSimulationFrame(0);
    emit runningChanged(true);
    if (handling_ == FrameHandling::Drop)
        schedule();
}

void EmissionClock::stop()
{
    timer_.stop();
    const bool wasRunning = running_;
    running_ = false;
    frames_ = FrameSchedule(handling_);
    view_.setSimulationFrame(0);
    if (wasRunning)
        emit runningChanged(false);
}

void EmissionClock::schedule()
{
    if (!running_)
        return;
    timer_.setInterval(std::max(0ns, frames_.nextDeadline() - elapsed_.durationElapsed()));
    timer_.start();
}
