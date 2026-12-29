// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/input.h"
#include "../../src/interaction/internal/camera.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {

using chaos::interaction::Camera;
using chaos::interaction::Quaternion;
using chaos::interaction::WheelInput;

constexpr double pi = 3.141592653589793238462643383279502884;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "camera-test.cpp:" << line << ": check failed: " << expression << '\n';
}

void expectNear(double actual, double expected, double tolerance, const char *label, int line)
{
    if (std::isfinite(actual) && std::abs(actual - expected) <= tolerance)
        return;
    ++failures;
    std::cerr << "camera-test.cpp:" << line << ": " << label << " actual=" << actual
              << " expected=" << expected << " tolerance=" << tolerance << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)
#define EXPECT_NEAR(actual, expected, tolerance) \
    expectNear((actual), (expected), (tolerance), #actual, __LINE__)

struct Vec2
{
    double x = 0.0;
    double y = 0.0;
};

struct Vec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

Vec3 add(const Vec3 &a, const Vec3 &b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 scale(const Vec3 &v, double factor)
{
    return {v.x * factor, v.y * factor, v.z * factor};
}

double dot(const Vec3 &a, const Vec3 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(const Vec3 &a, const Vec3 &b)
{
    return {a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}

struct Basis
{
    Vec3 x{1.0, 0.0, 0.0};
    Vec3 y{0.0, 1.0, 0.0};
    Vec3 z{0.0, 0.0, 1.0};
};

Vec3 rotateByQuaternion(const Quaternion &q, const Vec3 &v)
{
    const Vec3 axis{q.x, q.y, q.z};
    const Vec3 first = scale(cross(axis, v), 2.0);
    return add(add(v, scale(first, q.w)), cross(axis, first));
}

// Independent Rodrigues oracle: rotate the current basis columns by each delta
// directly through Rodrigues' rotation formula, i.e. premultiply.
Vec3 rodrigues(const Vec3 &unitAxis, double angleRadians, const Vec3 &v)
{
    const double cosine = std::cos(angleRadians);
    const double sine = std::sin(angleRadians);
    return add(add(scale(v, cosine), scale(cross(unitAxis, v), sine)),
               scale(unitAxis, dot(unitAxis, v) * (1.0 - cosine)));
}

Basis oracleRodriguesBasis(const std::vector<Vec2> &deltas)
{
    Basis basis;
    for (const Vec2 &delta : deltas) {
        const double length = std::hypot(delta.x, delta.y);
        if (!std::isfinite(length) || !(length > 0.0))
            continue;
        const Vec3 axis{delta.y / length, delta.x / length, 0.0};
        const double angleRadians = 0.5 * length * pi / 180.0;
        basis.x = rodrigues(axis, angleRadians, basis.x);
        basis.y = rodrigues(axis, angleRadians, basis.y);
        basis.z = rodrigues(axis, angleRadians, basis.z);
    }
    return basis;
}

Basis cameraBasis(const Quaternion &q)
{
    return {
        rotateByQuaternion(q, {1.0, 0.0, 0.0}),
        rotateByQuaternion(q, {0.0, 1.0, 0.0}),
        rotateByQuaternion(q, {0.0, 0.0, 1.0}),
    };
}

Vec3 eyeFromBasis(const Basis &basis)
{
    // worldToView = translate(0, 0, -10) * rotate(q); eye = R^-1 * (0, 0, 10).
    return {basis.x.z * 10.0, basis.y.z * 10.0, basis.z.z * 10.0};
}

bool sameComponents(const Quaternion &a, const Quaternion &b)
{
    return a.w == b.w && a.x == b.x && a.y == b.y && a.z == b.z;
}

void expectAxis(const Vec3 &actual, const Vec3 &expected, double tolerance,
                const char *label, int line)
{
    expectNear(actual.x, expected.x, tolerance, label, line);
    expectNear(actual.y, expected.y, tolerance, label, line);
    expectNear(actual.z, expected.z, tolerance, label, line);
}

void expectBasis(const Camera &camera, const Basis &expected, double tolerance,
                 const char *label, int line)
{
    const Basis actual = cameraBasis(camera.orientation);
    expectAxis(actual.x, expected.x, tolerance, label, line);
    expectAxis(actual.y, expected.y, tolerance, label, line);
    expectAxis(actual.z, expected.z, tolerance, label, line);
    const Vec3 eye = eyeFromBasis(actual);
    const Vec3 expectedEye = eyeFromBasis(expected);
    expectAxis(eye, expectedEye, tolerance * 10.0, label, line);
}

void checkUnit(const Camera &camera)
{
    const double length = std::sqrt(camera.orientation.w * camera.orientation.w +
                                    camera.orientation.x * camera.orientation.x +
                                    camera.orientation.y * camera.orientation.y +
                                    camera.orientation.z * camera.orientation.z);
    EXPECT(std::abs(length - 1.0) <= 1e-12);
}

void expectMatchesOracles(const Camera &camera, const std::vector<Vec2> &deltas)
{
    checkUnit(camera);
    const Basis expectedBasis = oracleRodriguesBasis(deltas);
    const Basis actualBasis = cameraBasis(camera.orientation);
    EXPECT_NEAR(actualBasis.x.x, expectedBasis.x.x, 1e-9);
    EXPECT_NEAR(actualBasis.x.y, expectedBasis.x.y, 1e-9);
    EXPECT_NEAR(actualBasis.x.z, expectedBasis.x.z, 1e-9);
    EXPECT_NEAR(actualBasis.y.x, expectedBasis.y.x, 1e-9);
    EXPECT_NEAR(actualBasis.y.y, expectedBasis.y.y, 1e-9);
    EXPECT_NEAR(actualBasis.y.z, expectedBasis.y.z, 1e-9);
    EXPECT_NEAR(actualBasis.z.x, expectedBasis.z.x, 1e-9);
    EXPECT_NEAR(actualBasis.z.y, expectedBasis.z.y, 1e-9);
    EXPECT_NEAR(actualBasis.z.z, expectedBasis.z.z, 1e-9);
}

// S0 fixture input_expectations.camera.camera_background_drag.
void checkBackgroundDragGolden()
{
    Camera camera;
    const Basis identity;
    expectBasis(camera, identity, 1e-9, "background initial", __LINE__);
    EXPECT_NEAR(eyeFromBasis(cameraBasis(camera.orientation)).x, 0.0, 1e-9);
    EXPECT_NEAR(eyeFromBasis(cameraBasis(camera.orientation)).y, 0.0, 1e-9);
    EXPECT_NEAR(eyeFromBasis(cameraBasis(camera.orientation)).z, 10.0, 1e-9);

    EXPECT(camera.orbit(0.0, 180.0));
    Basis first;
    first.y = {0.0, 0.0, 1.0};
    first.z = {0.0, -1.0, 0.0};
    expectBasis(camera, first, 1e-5, "background after_move_1", __LINE__);
    expectAxis(eyeFromBasis(cameraBasis(camera.orientation)),
               {0.0, 10.0, 0.0}, 1e-5, "after_move_1 eye", __LINE__);

    EXPECT(camera.orbit(0.0, 180.0));
    Basis second;
    second.y = {0.0, -1.0, 0.0};
    second.z = {0.0, 0.0, -1.0};
    expectBasis(camera, second, 1e-5, "background after_move_2", __LINE__);
    expectAxis(eyeFromBasis(cameraBasis(camera.orientation)),
               {0.0, 0.0, -10.0}, 1e-5, "after_move_2 eye", __LINE__);
    checkUnit(camera);
}

// S0 fixture input_expectations.camera.camera_diagonal_split.
void checkDiagonalSplitGolden()
{
    Camera single;
    EXPECT(single.orbit(360.0, 360.0));
    Basis expected;
    expected.x = {0.366872328979, 0.633127671021, 0.681582017381};
    expected.y = {0.633127671021, 0.366872328979, -0.681582017381};
    expected.z = {-0.681582017381, 0.681582017381, -0.266255342041};
    expectBasis(single, expected, 1e-5, "diagonal single", __LINE__);
    expectAxis(eyeFromBasis(cameraBasis(single.orientation)),
               {6.81582017381, -6.81582017381, -2.662553420414},
               1e-5, "diagonal single eye", __LINE__);

    Camera split;
    EXPECT(split.orbit(180.0, 180.0));
    EXPECT(split.orbit(180.0, 180.0));
    expectBasis(split, expected, 1e-5, "diagonal split", __LINE__);
    expectAxis(eyeFromBasis(cameraBasis(split.orientation)),
               {6.81582017381, -6.81582017381, -2.662553420414},
               1e-5, "diagonal split eye", __LINE__);

    const Basis one = cameraBasis(single.orientation);
    const Basis two = cameraBasis(split.orientation);
    EXPECT_NEAR(one.x.x, two.x.x, 1e-5);
    EXPECT_NEAR(one.x.y, two.x.y, 1e-5);
    EXPECT_NEAR(one.x.z, two.x.z, 1e-5);
    EXPECT_NEAR(one.y.x, two.y.x, 1e-5);
    EXPECT_NEAR(one.y.y, two.y.y, 1e-5);
    EXPECT_NEAR(one.y.z, two.y.z, 1e-5);
    EXPECT_NEAR(one.z.x, two.z.x, 1e-5);
    EXPECT_NEAR(one.z.y, two.z.y, 1e-5);
    EXPECT_NEAR(one.z.z, two.z.z, 1e-5);
    checkUnit(single);
    checkUnit(split);
}

// S0 fixture input_expectations.camera.camera_vertical_reversal.
void checkVerticalReversalGolden()
{
    Camera camera;
    const Basis identity;

    EXPECT(camera.orbit(0.0, 180.0));
    Basis vertical;
    vertical.y = {0.0, 0.0, 1.0};
    vertical.z = {0.0, -1.0, 0.0};
    expectBasis(camera, vertical, 1e-5, "vertical move", __LINE__);
    expectAxis(eyeFromBasis(cameraBasis(camera.orientation)),
               {0.0, 10.0, 0.0}, 1e-5, "vertical move eye", __LINE__);

    EXPECT(camera.orbit(0.0, 180.0));
    Basis crossing;
    crossing.y = {0.0, -1.0, 0.0};
    crossing.z = {0.0, 0.0, -1.0};
    expectBasis(camera, crossing, 1e-5, "crossing move", __LINE__);
    expectAxis(eyeFromBasis(cameraBasis(camera.orientation)),
               {0.0, 0.0, -10.0}, 1e-5, "crossing move eye", __LINE__);

    EXPECT(camera.orbit(0.0, -360.0));
    expectBasis(camera, identity, 1e-5, "restored reversal", __LINE__);
    expectAxis(eyeFromBasis(cameraBasis(camera.orientation)),
               {0.0, 0.0, 10.0}, 1e-5, "restored reversal eye", __LINE__);
    checkUnit(camera);
}

void checkOrbitMatrixAndOracle()
{
    const std::vector<std::vector<Vec2>> sequences{
        {{360.0, 360.0}},
        {{180.0, 180.0}, {180.0, 180.0}},
        {{60.0, 0.0}, {0.0, 80.0}},
        {{0.0, 80.0}, {60.0, 0.0}},
        {{0.0, 180.0}, {0.0, 180.0}, {0.0, -360.0}},
        {{45.0, -30.0}, {-12.0, 7.5}, {3.0, 2.0}, {0.0, 0.0}},
        {{1.0, 0.0}, {0.0, 1.0}, {-1.0, 0.0}, {0.0, -1.0}},
        {{-60.0, 0.0}},
        {{0.0, -80.0}},
        {{-45.0, -45.0}, {45.0, 45.0}},
        {{-120.0, 80.0}, {33.0, -27.0}, {9.5, 4.25}},
    };
    for (const auto &deltas : sequences) {
        Camera camera;
        camera.log2Zoom = 2.25;
        std::vector<Vec2> applied;
        for (const Vec2 &delta : deltas) {
            if (delta.x == 0.0 && delta.y == 0.0) {
                const Quaternion before = camera.orientation;
                EXPECT(!camera.orbit(delta.x, delta.y));
                EXPECT(sameComponents(camera.orientation, before));
                continue;
            }
            EXPECT(camera.orbit(delta.x, delta.y));
            applied.push_back(delta);
            expectMatchesOracles(camera, applied);
            EXPECT(camera.log2Zoom == 2.25);
        }
        checkUnit(camera);
    }

    // Different-axis order is receipt-order dependent and each order matches
    // its own independent oracle.
    Camera horizontalFirst;
    EXPECT(horizontalFirst.orbit(60.0, 0.0));
    EXPECT(horizontalFirst.orbit(0.0, 80.0));
    expectMatchesOracles(horizontalFirst, {{60.0, 0.0}, {0.0, 80.0}});
    Camera verticalFirst;
    EXPECT(verticalFirst.orbit(0.0, 80.0));
    EXPECT(verticalFirst.orbit(60.0, 0.0));
    expectMatchesOracles(verticalFirst, {{0.0, 80.0}, {60.0, 0.0}});
    const Basis firstAxes = cameraBasis(horizontalFirst.orientation);
    const Basis secondAxes = cameraBasis(verticalFirst.orientation);
    const double orderDifference = std::abs(firstAxes.x.x - secondAxes.x.x) +
                                   std::abs(firstAxes.x.y - secondAxes.x.y) +
                                   std::abs(firstAxes.x.z - secondAxes.x.z);
    EXPECT(orderDifference > 1e-3);

    // Negative deltas rotate the opposite way and cancel their positive
    // inverses while matching the independent Rodrigues oracle.
    Camera negativeInverse;
    EXPECT(negativeInverse.orbit(60.0, 0.0));
    EXPECT(negativeInverse.orbit(-60.0, 0.0));
    expectMatchesOracles(negativeInverse, {{60.0, 0.0}, {-60.0, 0.0}});
    expectBasis(negativeInverse, Basis{}, 1e-9, "negative inverse", __LINE__);

    // Tiny deltas whose half-angle underflows to zero produce an identity
    // rotation, so the orientation did not change and orbit reports false.
    Camera underflow;
    const Quaternion underflowBefore = underflow.orientation;
    const double underflowZoom = underflow.log2Zoom;
    EXPECT(!underflow.orbit(std::numeric_limits<double>::denorm_min(), 0.0));
    EXPECT(!underflow.orbit(0.0, std::numeric_limits<double>::denorm_min()));
    EXPECT(sameComponents(underflow.orientation, underflowBefore));
    EXPECT(underflow.log2Zoom == underflowZoom);
    checkUnit(underflow);

    // Zero and non-finite deltas leave the unit orientation exact.
    Camera camera;
    EXPECT(camera.orbit(25.0, -10.0));
    const Quaternion before = camera.orientation;
    const double zoomBefore = camera.log2Zoom;
    EXPECT(!camera.orbit(0.0, 0.0));
    EXPECT(!camera.orbit(std::numeric_limits<double>::quiet_NaN(), 1.0));
    EXPECT(!camera.orbit(1.0, std::numeric_limits<double>::quiet_NaN()));
    EXPECT(!camera.orbit(std::numeric_limits<double>::infinity(), 0.0));
    EXPECT(!camera.orbit(0.0, -std::numeric_limits<double>::infinity()));
    EXPECT(sameComponents(camera.orientation, before));
    EXPECT(camera.log2Zoom == zoomBefore);
    checkUnit(camera);
}

void expectZoom(const Camera &camera, double expectedLog2, double expectedScale,
                const char *label, int line)
{
    expectNear(camera.log2Zoom, expectedLog2, 1e-9, label, line);
    const double actualScale = 60.0 * std::exp2(camera.log2Zoom);
    const double scaleTolerance = 1e-5 * std::max(1.0, std::abs(expectedScale));
    expectNear(actualScale, expectedScale, scaleTolerance, label, line);
}

bool applyWheelSameOrientation(Camera &camera, const WheelInput &input)
{
    const Quaternion before = camera.orientation;
    const bool changed = camera.applyWheel(input);
    EXPECT(sameComponents(camera.orientation, before));
    return changed;
}

void checkWheelGoldenAndMatrix()
{
    Camera camera;
    const Quaternion initialOrientation = camera.orientation;
    expectZoom(camera, 0.0, 60.0, "wheel initial", __LINE__);

    EXPECT(applyWheelSameOrientation(camera, WheelInput{0.0, 120.0, 0.0, 0.0}));
    expectZoom(camera, 0.125, 65.430463959915, "angle_plus_120", __LINE__);

    EXPECT(applyWheelSameOrientation(camera, WheelInput{0.0, -120.0, 0.0, 0.0}));
    expectZoom(camera, 0.0, 60.0, "angle_minus_120", __LINE__);

    EXPECT(!applyWheelSameOrientation(camera, WheelInput{120.0, 0.0, 0.0, 0.0}));
    expectZoom(camera, 0.0, 60.0, "horizontal_angle_120", __LINE__);

    EXPECT(!applyWheelSameOrientation(camera, WheelInput{}));
    expectZoom(camera, 0.0, 60.0, "zero_delta", __LINE__);

    EXPECT(applyWheelSameOrientation(camera, WheelInput{0.0, 0.0, 0.0, -10.0}));
    expectZoom(camera, -0.010416666667, 59.568343229476, "pixel_minus_10", __LINE__);

    EXPECT(applyWheelSameOrientation(camera, WheelInput{0.0, 1000000.0, 0.0, 0.0}));
    expectZoom(camera, 12.0, 245760.0, "max_zoom", __LINE__);

    EXPECT(applyWheelSameOrientation(camera, WheelInput{0.0, -120.0, 0.0, 0.0}));
    expectZoom(camera, 11.875, 225362.91365798, "after_max_back_120", __LINE__);

    EXPECT(applyWheelSameOrientation(camera, WheelInput{0.0, -1000000.0, 0.0, 0.0}));
    expectZoom(camera, -12.0, 0.0146484375, "min_zoom", __LINE__);

    EXPECT(applyWheelSameOrientation(camera, WheelInput{0.0, 120.0, 0.0, 0.0}));
    expectZoom(camera, -11.875, 0.015974234365, "after_min_forward_120", __LINE__);

    // Vertical angle has priority over pixel-Y; horizontal components are
    // ignored while pixel-Y remains the vertical fallback.
    Camera priority;
    EXPECT(applyWheelSameOrientation(priority, WheelInput{999.0, 120.0, 999.0, -10.0}));
    expectZoom(priority, 0.125, 65.430463959915, "angle priority", __LINE__);
    Camera fallback;
    EXPECT(applyWheelSameOrientation(fallback, WheelInput{500.0, 0.0, 500.0, 30.0}));
    expectZoom(fallback, 0.03125, 60.0 * std::exp2(0.03125), "pixel fallback", __LINE__);

    // Non-default zoom, zero/horizontal and non-finite exact no-ops.
    Camera nonDefault;
    nonDefault.log2Zoom = 3.25;
    const Quaternion orientationBefore = nonDefault.orientation;
    EXPECT(!applyWheelSameOrientation(nonDefault, WheelInput{120.0, 0.0, 0.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(nonDefault, WheelInput{}));
    EXPECT(!applyWheelSameOrientation(nonDefault, WheelInput{0.0, 0.0, 120.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(
        nonDefault, WheelInput{0.0, std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(
        nonDefault, WheelInput{0.0, std::numeric_limits<double>::infinity(), 0.0, 0.0}));
    // A non-finite selected vertical angle is rejected rather than falling
    // back to a finite pixel-Y, and two non-finite components stay rejected.
    EXPECT(!applyWheelSameOrientation(
        nonDefault,
        WheelInput{0.0, std::numeric_limits<double>::quiet_NaN(), 0.0, 30.0}));
    EXPECT(!applyWheelSameOrientation(
        nonDefault,
        WheelInput{0.0, std::numeric_limits<double>::infinity(), 0.0, -10.0}));
    EXPECT(!applyWheelSameOrientation(
        nonDefault,
        WheelInput{0.0, std::numeric_limits<double>::quiet_NaN(), 0.0,
                   std::numeric_limits<double>::infinity()}));
    EXPECT(!applyWheelSameOrientation(
        nonDefault, WheelInput{0.0, 0.0, 0.0, std::numeric_limits<double>::quiet_NaN()}));
    EXPECT(!applyWheelSameOrientation(
        nonDefault, WheelInput{0.0, 0.0, 0.0, std::numeric_limits<double>::infinity()}));
    EXPECT(!applyWheelSameOrientation(
        nonDefault, WheelInput{0.0, 0.0, 0.0, -std::numeric_limits<double>::infinity()}));
    EXPECT(nonDefault.log2Zoom == 3.25);
    EXPECT(sameComponents(nonDefault.orientation, orientationBefore));

    EXPECT(applyWheelSameOrientation(nonDefault, WheelInput{0.0, 120.0, 0.0, 0.0}));
    expectZoom(nonDefault, 3.375, 60.0 * std::exp2(3.375), "non-default angle", __LINE__);

    // Wheel zoom preserves a rotated non-default orientation as well.
    Camera rotated;
    EXPECT(rotated.orbit(25.0, -10.0));
    const Quaternion rotatedOrientation = rotated.orientation;
    EXPECT(applyWheelSameOrientation(rotated, WheelInput{0.0, 120.0, 0.0, 0.0}));
    EXPECT(rotated.log2Zoom > 0.0);
    EXPECT(!applyWheelSameOrientation(rotated, WheelInput{}));
    EXPECT(applyWheelSameOrientation(rotated, WheelInput{0.0, 0.0, 0.0, -10.0}));
    EXPECT(sameComponents(rotated.orientation, rotatedOrientation));

    Camera upper;
    upper.log2Zoom = 11.9;
    const Quaternion upperOrientation = upper.orientation;
    EXPECT(applyWheelSameOrientation(upper, WheelInput{0.0, 120.0, 0.0, 0.0}));
    EXPECT(upper.log2Zoom == 12.0);
    // Zero and horizontal wheel no-ops at the upper clamp edge.
    EXPECT(!applyWheelSameOrientation(upper, WheelInput{}));
    EXPECT(!applyWheelSameOrientation(upper, WheelInput{120.0, 0.0, 0.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(upper, WheelInput{0.0, 0.0, 120.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(upper, WheelInput{0.0, 120.0, 0.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(
        upper, WheelInput{0.0, 0.0, 0.0, std::numeric_limits<double>::quiet_NaN()}));
    EXPECT(!applyWheelSameOrientation(
        upper, WheelInput{0.0, 0.0, 0.0, std::numeric_limits<double>::infinity()}));
    EXPECT(upper.log2Zoom == 12.0);
    EXPECT(sameComponents(upper.orientation, upperOrientation));

    Camera lower;
    lower.log2Zoom = -11.9;
    const Quaternion lowerOrientation = lower.orientation;
    EXPECT(applyWheelSameOrientation(lower, WheelInput{0.0, -120.0, 0.0, 0.0}));
    EXPECT(lower.log2Zoom == -12.0);
    // Zero and horizontal wheel no-ops at the lower clamp edge.
    EXPECT(!applyWheelSameOrientation(lower, WheelInput{}));
    EXPECT(!applyWheelSameOrientation(lower, WheelInput{120.0, 0.0, 0.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(lower, WheelInput{0.0, 0.0, 120.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(lower, WheelInput{0.0, -120.0, 0.0, 0.0}));
    EXPECT(!applyWheelSameOrientation(
        lower, WheelInput{0.0, 0.0, 0.0, std::numeric_limits<double>::quiet_NaN()}));
    EXPECT(!applyWheelSameOrientation(
        lower, WheelInput{0.0, 0.0, 0.0, -std::numeric_limits<double>::infinity()}));
    EXPECT(lower.log2Zoom == -12.0);
    EXPECT(sameComponents(lower.orientation, lowerOrientation));

    EXPECT(sameComponents(camera.orientation, initialOrientation));
}

} // namespace

int main()
{
    checkBackgroundDragGolden();
    checkDiagonalSplitGolden();
    checkVerticalReversalGolden();
    checkOrbitMatrixAndOracle();
    checkWheelGoldenAndMatrix();

    if (failures != 0) {
        std::cerr << failures << " camera check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "camera-test: all checks passed\n";
    return EXIT_SUCCESS;
}
