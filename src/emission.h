// Created by GPT-6.3 Astra.
#pragma once

#include <QChronoTimer>
#include <QElapsedTimer>

#include <chrono>

class SpaceView;

constexpr qint64 framesPerSecond = 60;

struct Shells
{
    qint64 frame;

    qint64 count() const { return frame / framesPerSecond + 1; }
    double radius(qint64 emission, double zoom) const
    {
        return (frame - emission * framesPerSecond) * zoom;
    }
};

enum class FrameHandling { Drop, Slowdown };
FrameHandling readFrameHandling(const QString &path);

class FrameSchedule
{
public:
    explicit FrameSchedule(FrameHandling handling) : handling_(handling) {}

    qint64 frame() const { return frame_; }
    std::chrono::nanoseconds nextDeadline() const;
    void advance(std::chrono::nanoseconds elapsed);

private:
    FrameHandling handling_;
    qint64 frame_ = 0;
    qint64 nextSlot_ = 1;
};

class EmissionClock
{
public:
    EmissionClock(SpaceView &view, FrameHandling handling);

private:
    void schedule();

    QElapsedTimer elapsed_;
    QChronoTimer timer_;
    FrameSchedule frames_;
};
