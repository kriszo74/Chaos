// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "camera.h"
#include "chaos/interaction/input.h"

namespace chaos::interaction {

// Intents returned by pointer dispatch after camera updates are applied.
struct PointerEffects
{
    bool cameraChanged = false;
    bool requestSourcePopup = false;
    bool requestResolutionPopup = false;
};

// Qt-free pointer gesture arbitration owning one camera. The live desktop
// keeps its own SpaceView handler; this engine reproduces that policy and is
// hidden behind the Interaction facade for production consumers.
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
