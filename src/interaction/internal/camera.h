// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/interaction/input.h"

namespace chaos::interaction {

// Plain-value camera policy shared by the Qt-free interaction engine and the
// live desktop path parity checks. Hidden behind the Interaction facade for
// production consumers.
struct Camera
{
    Quaternion orientation;
    double log2Zoom = 0.0;

    // Orbit about the origin: axis (dy, dx, 0), angle 0.5 degrees per pixel of
    // delta length, premultiplied and normalized. Zero or non-finite deltas
    // leave the camera untouched. Returns whether the orientation changed.
    bool orbit(double dx, double dy);

    // Wheel zoom: vertical angle delta first, then pixel-Y fallback only when
    // the vertical angle is exactly zero; horizontal and zero deltas are
    // ignored; a selected non-finite delta leaves the camera untouched; 960
    // delta units per doubling, clamped to [-12, 12]. Returns whether log2Zoom
    // changed.
    bool applyWheel(const WheelInput &input);
};

} // namespace chaos::interaction
