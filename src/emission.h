// Created by GPT-6.3 Astra.
#pragma once

#include <QChronoTimer>
#include <QElapsedTimer>
#include <QObject>

#include <chrono>
#include <vector>

class SpaceView;

constexpr qint64 framesPerSecond = 60;
constexpr qint64 finalFrame = 10 * framesPerSecond;

struct WaveGeometry
{
    qint64 emission;
    double centerX;
    double radius;
};

struct SimulationGeometry
{
    double sourceX = 0.0;
    std::vector<WaveGeometry> waves;
};

SimulationGeometry simulationGeometry(qint64 frame, double av);

enum class FrameHandling { Drop, Slowdown };
enum class RunPhase { Stopped, Running, Paused, Held };
FrameHandling readFrameHandling(const QString &path);
int readPreviewCount(const QString &path);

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

class EmissionClock : public QObject
{
    Q_OBJECT

public:
    EmissionClock(SpaceView &view, FrameHandling handling);
    RunPhase phase() const { return phase_; }
    bool isRunning() const { return phase_ == RunPhase::Running; }
    bool isPaused() const { return phase_ == RunPhase::Paused; }
    bool isHeld() const { return phase_ == RunPhase::Held; }
    void toggle();
    void stop();

signals:
    void runStarted();
    void phaseChanged(RunPhase phase);

private:
    void start();
    void pause();
    void resume();
    void hold();
    void reset();
    void schedule();
    std::chrono::nanoseconds elapsedSinceStart() const;

    SpaceView &view_;
    FrameHandling handling_;
    RunPhase phase_ = RunPhase::Stopped;
    QElapsedTimer elapsed_;
    std::chrono::nanoseconds accumulated_{0};
    QChronoTimer timer_;
    FrameSchedule frames_;
};
