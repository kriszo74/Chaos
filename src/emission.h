// Created by GPT-6.3 Astra.
#pragma once

#include "chaos/interaction/values.h"

#include <QObject>

#include <memory>
#include <string_view>

class SpaceView;
class SessionDriver;
namespace chaos::interaction { struct Session; }

using FrameHandling = chaos::interaction::FrameHandling;
using RunPhase = chaos::interaction::RunPhase;

// Qt timer/signal adapter around one Interaction session. The session is the
// only writer of run state; this adapter only presents returned views and
// forwards commands through the SessionDriver edge.
class EmissionClock : public QObject
{
    Q_OBJECT

public:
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
    EmissionClock(SpaceView &view, FrameHandling handling, chaos::interaction::Session session);

    SpaceView &view_;
    FrameHandling handling_;
    RunPhase phase_ = RunPhase::Stopped;
    std::unique_ptr<SessionDriver> sessionDriver_;
};
