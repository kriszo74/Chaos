// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

namespace chaos::interaction {

// Quaternion in (w, x, y, z) order, matching QQuaternion's component order.
struct Quaternion
{
    double w = 1.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

// One wheel event's deltas in Qt's QWheelEvent naming. Only the vertical
// angle (then pixel-Y fallback) participates in zoom, matching SpaceView.
struct WheelInput
{
    double angleX = 0.0;
    double angleY = 0.0;
    double pixelX = 0.0;
    double pixelY = 0.0;
};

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

} // namespace chaos::interaction
