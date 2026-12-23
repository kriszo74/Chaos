// Created by GPT-6.3 Astra.
#include "emission.h"
#include "space-view.h"

#include <QFile>

#include <algorithm>

using namespace std::chrono;
using FrameDuration = duration<qint64, std::ratio<1, framesPerSecond>>;

FrameHandling readFrameHandling(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return FrameHandling::Drop;

    // The configuration consists of one top-level string and optional comments.
    bool found = false;
    while (!file.atEnd()) {
        const auto line = file.readLine().split('#').first().trimmed();
        if (line.isEmpty())
            continue;
        const auto parts = line.split('=');
        if (found || parts.size() != 2)
            return FrameHandling::Drop;
        const auto key = parts.first().trimmed();
        if (key != "frame_handling" && key != "\"frame_handling\"" && key != "'frame_handling'")
            return FrameHandling::Drop;
        const auto value = parts.last().trimmed();
        if (value != "\"slowdown\"" && value != "'slowdown'")
            return FrameHandling::Drop;
        found = true;
    }
    return found && file.error() == QFile::NoError ? FrameHandling::Slowdown : FrameHandling::Drop;
}

nanoseconds FrameSchedule::nextDeadline() const
{
    return ceil<nanoseconds>(FrameDuration(nextSlot_));
}

void FrameSchedule::advance(nanoseconds elapsed)
{
    const auto slot = floor<FrameDuration>(elapsed).count();
    if (slot < nextSlot_)
        return;

    frame_ = handling_ == FrameHandling::Drop ? slot : frame_ + 1;
    // Keep the 60 Hz phase without accumulating a backlog of missed deadlines.
    nextSlot_ = slot + 1;
}

EmissionClock::EmissionClock(SpaceView &view, FrameHandling handling) : frames_(handling)
{
    elapsed_.start();
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setSingleShot(true);
    timer_.callOnTimeout(&view, [this, &view, handling] {
        frames_.advance(elapsed_.durationElapsed());
        view.setSimulationFrame(frames_.frame());
        if (handling == FrameHandling::Drop) {
            view.repaint();
            schedule();
        }
    });

    if (handling == FrameHandling::Slowdown) {
        // Wait for frame zero too. Extra paints while waiting cannot restart the timer.
        QObject::connect(&view, &SpaceView::framePainted, &timer_, [this] {
            if (!timer_.isActive())
                schedule();
        });
    } else {
        schedule();
    }
    view.setSimulationFrame(0);
}

void EmissionClock::schedule()
{
    timer_.setInterval(std::max(0ns, frames_.nextDeadline() - elapsed_.durationElapsed()));
    timer_.start();
}
