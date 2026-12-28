// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "interaction/camera.h"

#include <algorithm>
#include <cmath>

namespace chaos::interaction {
namespace {

constexpr double pi = 3.141592653589793238462643383279502884;
constexpr double degreesPerPixel = 0.5;
constexpr double deltasPerDoubling = 960.0;
constexpr double minimumLog2Zoom = -12.0;
constexpr double maximumLog2Zoom = 12.0;

Quaternion multiply(const Quaternion &left, const Quaternion &right)
{
    return {
        left.w * right.w - left.x * right.x - left.y * right.y - left.z * right.z,
        left.w * right.x + left.x * right.w + left.y * right.z - left.z * right.y,
        left.w * right.y - left.x * right.z + left.y * right.w + left.z * right.x,
        left.w * right.z + left.x * right.y - left.y * right.x + left.z * right.w,
    };
}

bool normalize(Quaternion &quaternion)
{
    const double length = std::sqrt(quaternion.w * quaternion.w +
                                    quaternion.x * quaternion.x +
                                    quaternion.y * quaternion.y +
                                    quaternion.z * quaternion.z);
    if (!std::isfinite(length) || !(length > 0.0))
        return false;
    quaternion.w /= length;
    quaternion.x /= length;
    quaternion.y /= length;
    quaternion.z /= length;
    return true;
}

} // namespace

bool Camera::orbit(double dx, double dy)
{
    if (!std::isfinite(dx) || !std::isfinite(dy))
        return false;
    const double length = std::hypot(dx, dy);
    if (!std::isfinite(length) || !(length > 0.0))
        return false;

    const double angleDegrees = length * degreesPerPixel;
    const double halfAngleRadians = angleDegrees * 0.5 * pi / 180.0;
    const double sine = std::sin(halfAngleRadians);
    const double cosine = std::cos(halfAngleRadians);
    const double axisX = dy / length;
    const double axisY = dx / length;
    const Quaternion rotation{cosine, axisX * sine, axisY * sine, 0.0};

    Quaternion next = multiply(rotation, orientation);
    if (!normalize(next))
        return false;
    if (next.w == orientation.w && next.x == orientation.x &&
        next.y == orientation.y && next.z == orientation.z)
        return false;
    orientation = next;
    return true;
}

bool Camera::applyWheel(const WheelInput &input)
{
    const double delta = input.angleY != 0.0 ? input.angleY : input.pixelY;
    if (!std::isfinite(delta) || delta == 0.0)
        return false;
    const double previous = log2Zoom;
    log2Zoom = std::clamp(log2Zoom + delta / deltasPerDoubling,
                          minimumLog2Zoom, maximumLog2Zoom);
    return log2Zoom != previous;
}

} // namespace chaos::interaction
