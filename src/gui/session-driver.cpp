// Created by GPT-6.1 Terra (openai/gpt-6.1-terra).
#include "session-driver.h"

#include <algorithm>
#include <utility>

using namespace chaos::interaction;

SessionDriver::SessionDriver(Session session, Present present)
    : session_(std::move(session)), present_(std::move(present))
{
    elapsed_.start();
    timer_.setParent(this);
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setSingleShot(true);
}

std::unique_ptr<SessionDriver> SessionDriver::open(std::string_view bytes, bool readFailed,
                                                   Present present)
{
    auto opened = Session::open(bytes, readFailed);
    if (!opened.session)
        return {};
    return std::make_unique<SessionDriver>(std::move(*opened.session), std::move(present));
}

void SessionDriver::toggle() { dispatch(SessionInput::toggle()); }
void SessionDriver::stop() { dispatch(SessionInput::stop()); }
void SessionDriver::setAv(double value) { dispatch(SessionInput::setAv(value)); }
void SessionDriver::setResolution(int value) { dispatch(SessionInput::setResolution(value)); }

std::chrono::nanoseconds SessionDriver::now() const
{
    return std::chrono::nanoseconds(elapsed_.nsecsElapsed());
}

FrameView SessionDriver::view() const
{
    return session_.view();
}

void SessionDriver::enqueue(Callback callback)
{
    pending_.push_back(std::move(callback));
    if (processing_)
        return;
    processing_ = true;
    while (!pending_.empty()) {
        auto next = std::move(pending_.front());
        pending_.pop_front();
        next();
    }
    processing_ = false;
}

void SessionDriver::dispatch(const SessionInput &input)
{
    enqueue([this, input] {
        const auto result = session_.dispatch(input, now());
        if (result.outcome == SessionOutcome::Applied)
            present(result.effects);
    });
}

void SessionDriver::painted()
{
    if (!paintToken_)
        return;
    painted(*paintToken_);
}

std::optional<CallbackToken> SessionDriver::pendingPaintToken() const
{
    return paintToken_;
}

std::optional<CallbackToken> SessionDriver::pendingWakeToken() const
{
    return wakeToken_;
}

void SessionDriver::wake(const CallbackToken &token)
{
    enqueue([this, token] {
        if (!wakeToken_ || *wakeToken_ != token)
            return;
        timer_.stop();
        wakeToken_.reset();
        present(session_.wake(token, now()));
    });
}

void SessionDriver::painted(const CallbackToken &token)
{
    enqueue([this, token] {
        if (!paintToken_ || *paintToken_ != token)
            return;
        paintToken_.reset();
        present(session_.painted(token, now()));
    });
}

void SessionDriver::present(const SessionEffects &effects)
{
    if (effects.timer == TimerAction::Cancel) {
        timer_.stop();
        QObject::disconnect(timeoutConnection_);
        wakeToken_.reset();
        paintToken_.reset();
    } else if (effects.timer == TimerAction::Arm && effects.wakeToken) {
        timer_.stop();
        QObject::disconnect(timeoutConnection_);
        wakeToken_ = effects.wakeToken;
        const auto token = *wakeToken_;
        timeoutConnection_ = QObject::connect(&timer_, &QChronoTimer::timeout, &timer_,
                                               [this, token] { wake(token); });
        timer_.setInterval(std::max(std::chrono::nanoseconds::zero(), effects.deadline - now()));
        timer_.start();
    }
    if (effects.paintToken)
        paintToken_ = effects.paintToken;
    if (present_)
        present_(session_.view(), effects);
}
