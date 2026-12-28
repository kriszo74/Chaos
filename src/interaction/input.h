// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "interaction/camera.h"

namespace chaos::interaction {

enum class PointerAction { Press, Move, Release, Cancel };

// Bitmask of mouse buttons carried by a pointer input.
enum class PointerButton : unsigned {
    None = 0u,
    Left = 1u << 0,
    Right = 1u << 1,
};

inline constexpr PointerButton operator|(PointerButton left, PointerButton right)
{
    return static_cast<PointerButton>(static_cast<unsigned>(left) |
                                      static_cast<unsigned>(right));
}

inline constexpr PointerButton operator&(PointerButton left, PointerButton right)
{
    return static_cast<PointerButton>(static_cast<unsigned>(left) &
                                      static_cast<unsigned>(right));
}

inline constexpr bool hasButton(PointerButton mask, PointerButton button)
{
    return (mask & button) != PointerButton::None;
}

// Physical target resolved by the GUI's hit testing before dispatch.
enum class HitTarget { Scene, Source, Overlay };

// Plain-value pointer event. Coordinates are logical pixels in view space.
struct PointerInput
{
    PointerAction action = PointerAction::Move;
    PointerButton changedButton = PointerButton::None;
    PointerButton heldMask = PointerButton::None;
    double x = 0.0;
    double y = 0.0;
    HitTarget target = HitTarget::Scene;
    // Caller-supplied Manhattan drag threshold. The default is a plain
    // convenience; Qt callers should pass QApplication::startDragDistance().
    double dragThreshold = 10.0;
};

// Intents returned by pointer dispatch after camera updates are applied.
struct PointerEffects
{
    bool cameraChanged = false;
    bool requestSourcePopup = false;
    bool requestResolutionPopup = false;
};

// Qt-free pointer gesture arbitration owning one camera. The live desktop
// keeps its own SpaceView handler; this engine reproduces that policy.
class InputEngine
{
public:
    const Camera &camera() const { return camera_; }

    // Dispatches one press, move, release or cancel. Cancel discards any
    // pending click or active drag. Overlay targets are ignored.
    PointerEffects dispatch(const PointerInput &input);

    // Dispatches one wheel event. Returns whether the zoom changed.
    bool dispatchWheel(const WheelInput &input);

private:
    void clearLeftGesture();

    Camera camera_;
    bool leftActive_ = false;
    bool sourceClickPending_ = false;
    double pressX_ = 0.0;
    double pressY_ = 0.0;
    double dragX_ = 0.0;
    double dragY_ = 0.0;
};

} // namespace chaos::interaction
