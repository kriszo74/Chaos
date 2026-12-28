// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "interaction/input.h"

#include <cmath>
#include <cstdlib>

namespace chaos::interaction {

void InputEngine::clearLeftGesture()
{
    leftActive_ = false;
    sourceClickPending_ = false;
    pressX_ = 0.0;
    pressY_ = 0.0;
    dragX_ = 0.0;
    dragY_ = 0.0;
}

PointerEffects InputEngine::dispatch(const PointerInput &input)
{
    PointerEffects effects;
    if (input.action == PointerAction::Cancel) {
        clearLeftGesture();
        return effects;
    }
    if (input.target == HitTarget::Overlay) {
        if (input.action == PointerAction::Release &&
            hasButton(input.changedButton, PointerButton::Left))
            clearLeftGesture();
        return effects;
    }

    switch (input.action) {
    case PointerAction::Press:
        if (hasButton(input.changedButton, PointerButton::Left)) {
            leftActive_ = true;
            sourceClickPending_ = input.target == HitTarget::Source;
            pressX_ = dragX_ = input.x;
            pressY_ = dragY_ = input.y;
        }
        if (hasButton(input.changedButton, PointerButton::Right)) {
            if (input.target == HitTarget::Scene || input.target == HitTarget::Source)
                effects.requestResolutionPopup = true;
        }
        break;

    case PointerAction::Move:
        if (!leftActive_ || !hasButton(input.heldMask, PointerButton::Left))
            break;
        if (!std::isfinite(input.x) || !std::isfinite(input.y))
            break;
        if (sourceClickPending_) {
            const double distance =
                std::abs(input.x - pressX_) + std::abs(input.y - pressY_);
            if (distance < input.dragThreshold)
                break;
            sourceClickPending_ = false;
        }
        if (camera_.orbit(input.x - dragX_, input.y - dragY_))
            effects.cameraChanged = true;
        dragX_ = input.x;
        dragY_ = input.y;
        break;

    case PointerAction::Release:
        if (hasButton(input.changedButton, PointerButton::Left)) {
            if (leftActive_ && sourceClickPending_ &&
                input.target == HitTarget::Source) {
                const double distance =
                    std::abs(input.x - pressX_) + std::abs(input.y - pressY_);
                if (std::isfinite(distance) && distance < input.dragThreshold)
                    effects.requestSourcePopup = true;
            }
            clearLeftGesture();
        }
        break;

    case PointerAction::Cancel:
        // Handled above before the switch; kept for an exhaustive enum switch.
        break;
    }
    return effects;
}

bool InputEngine::dispatchWheel(const WheelInput &input)
{
    return camera_.applyWheel(input);
}

} // namespace chaos::interaction
