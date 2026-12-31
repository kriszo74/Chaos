// Created by GPT-6.3 Astra.
#include "emission.h"
#include "gui/session-driver.h"
#include "space-view.h"

#include <utility>

EmissionClock::EmissionClock(SpaceView &view, FrameHandling handling,
                             chaos::interaction::Session session)
    : view_(view), handling_(handling)
{
    phase_ = session.view().snapshot.phase;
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
    sessionDriver_->setParent(this);
    view_.attachSession(sessionDriver_.get());
}

std::unique_ptr<EmissionClock> EmissionClock::open(SpaceView &view, std::string_view bytes,
                                                   bool readFailed)
{
    auto opened = chaos::interaction::Session::open(bytes, readFailed);
    if (!opened.session)
        return {};
    return std::unique_ptr<EmissionClock>(
        new EmissionClock(view, opened.settings.frameHandling, std::move(*opened.session)));
}

EmissionClock::~EmissionClock()
{
    if (sessionDriver_)
        view_.attachSession(nullptr);
}

void EmissionClock::toggle()
{
    if (sessionDriver_)
        sessionDriver_->toggle();
}

void EmissionClock::stop()
{
    if (sessionDriver_)
        sessionDriver_->stop();
}
