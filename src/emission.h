// Created by GPT-6.3 Astra.
#pragma once

#include "chaos/simulation/geometry.h"
#include "chaos/simulation/schedule.h"
#include "chaos/simulation/values/snapshot.h"
#include "chaos/simulation/values/startup.h"

#include <QChronoTimer>
#include <QColor>
#include <QElapsedTimer>
#include <QObject>

#include <chrono>
#include <memory>
#include <string_view>
#include <vector>

class SpaceView;
class SessionDriver;
namespace chaos::interaction { struct Session; }

constexpr qint64 framesPerSecond = chaos::simulation::framesPerSecond;
constexpr qint64 finalFrame = chaos::simulation::finalFrame;

// Compatibility aliases expose the pure core value types and frame constants.
// chaos::simulation::Frame is the intentional signed 64-bit core frame type; the
// legacy desktop helper below keeps its qint64 signature and forwards to the core.
static_assert(sizeof(qint64) == sizeof(chaos::simulation::Frame),
              "qint64 and chaos::simulation::Frame must have the same width");
using WaveGeometry = chaos::simulation::WaveGeometry;
using SimulationGeometry = chaos::simulation::SimulationGeometry;

struct ImpulseRendering
{
    bool rendered = false;
    QColor color;
};

SimulationGeometry simulationGeometry(qint64 frame, double av, int resolution = 1);
ImpulseRendering impulseRendering(const WaveGeometry &wave, bool alternatingEnabled, int chosenColorIndex,
                                  bool complementaryDisplayEnabled);
QColor sourceColor(qint64 frame, bool alternatingEnabled, int chosenColorIndex);

using chaos::simulation::FrameHandling;
using RunPhase = chaos::simulation::RunPhase;
FrameHandling readFrameHandling(const QString &path);
int readPreviewCount(const QString &path);
int readResolution(const QString &path);
bool readAlternatingSettings(const QString &path);
bool readComplementaryDisplay(const QString &path);

class FrameSchedule
{
public:
    explicit FrameSchedule(FrameHandling handling) : schedule_(handling) {}

    qint64 frame() const { return frame_; }
    std::chrono::nanoseconds nextDeadline() const { return schedule_.nextDeadline(); }
    void advance(std::chrono::nanoseconds elapsed);

private:
    chaos::simulation::FrameSchedule schedule_;
    qint64 frame_ = 0;
};

class EmissionClock : public QObject
{
    Q_OBJECT

public:
    EmissionClock(SpaceView &view, FrameHandling handling);
    EmissionClock(SpaceView &view, FrameHandling handling, chaos::interaction::Session session);
    static std::unique_ptr<EmissionClock> open(SpaceView &view, std::string_view bytes,
                                               bool readFailed = false);
    ~EmissionClock() override;
    RunPhase phase() const { return phase_; }
    FrameHandling handling() const { return handling_; }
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
    std::unique_ptr<SessionDriver> sessionDriver_;
};
