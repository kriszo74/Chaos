// Created by GPT-6.1 Terra (openai/gpt-6.1-terra).
#pragma once

#include "chaos/interaction/session.h"

#include <QChronoTimer>
#include <QElapsedTimer>

#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string_view>

// Qt scheduling edge. It is not connected to the desktop until the complete
// ownership switch: the existing clock remains the sole live writer meanwhile.
class SessionDriver : public QObject
{
public:
    using Present = std::function<void(const chaos::interaction::FrameView &,
                                       const chaos::interaction::SessionEffects &)>;

    SessionDriver(chaos::interaction::Session session, Present present);
    static std::unique_ptr<SessionDriver> open(std::string_view bytes, bool readFailed,
                                               Present present);
    void dispatch(const chaos::interaction::SessionInput &input);
    void toggle();
    void stop();
    void setAv(double value);
    void setResolution(int value);
    void painted();
    void painted(const chaos::interaction::CallbackToken &token);
    std::optional<chaos::interaction::CallbackToken> pendingPaintToken() const;
    void wake(const chaos::interaction::CallbackToken &token);
    std::optional<chaos::interaction::CallbackToken> pendingWakeToken() const;
    chaos::interaction::FrameView view() const;

private:
    using Callback = std::function<void()>;
    void enqueue(Callback callback);
    void present(const chaos::interaction::SessionEffects &effects);
    std::chrono::nanoseconds now() const;

    chaos::interaction::Session session_;
    Present present_;
    QElapsedTimer elapsed_;
    QChronoTimer timer_;
    QMetaObject::Connection timeoutConnection_;
    std::optional<chaos::interaction::CallbackToken> wakeToken_;
    std::optional<chaos::interaction::CallbackToken> paintToken_;
    std::deque<Callback> pending_;
    bool processing_ = false;
};
