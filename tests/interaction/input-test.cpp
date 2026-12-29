// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/input.h"
#include "chaos/interaction/values.h"
#include "../../src/interaction/internal/input.h"
#include "chaos/simulation/simulation.h"

#include "../simulation/fixtures.h"

#include <array>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <utility>

namespace {

namespace fixtures = chaos::simulation::fixtures;

using chaos::interaction::HitTarget;
using chaos::interaction::InputEngine;
using chaos::interaction::PointerAction;
using chaos::interaction::PointerButton;
using chaos::interaction::PointerEffects;
using chaos::interaction::PointerInput;
using chaos::interaction::Quaternion;
using chaos::interaction::RunPhase;
using chaos::interaction::SimulationConfig;
using chaos::interaction::Snapshot;
using chaos::interaction::SourcePhase;
using chaos::interaction::WheelInput;
using chaos::simulation::ApplyResult;
using chaos::simulation::Command;
using chaos::simulation::Outcome;
using chaos::simulation::Simulation;

constexpr double pi = 3.141592653589793238462643383279502884;
constexpr double orbitTolerance = 1e-5;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "input-test.cpp:" << line << ": check failed: " << expression << '\n';
}

void expectNear(double actual, double expected, double tolerance, const char *label, int line)
{
    if (std::isfinite(actual) && std::abs(actual - expected) <= tolerance)
        return;
    ++failures;
    std::cerr << "input-test.cpp:" << line << ": " << label << " actual=" << actual
              << " expected=" << expected << " tolerance=" << tolerance << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)
#define EXPECT_NEAR(actual, expected, tolerance) \
    expectNear((actual), (expected), (tolerance), #actual, __LINE__)

PointerInput press(PointerButton button, double x, double y, HitTarget target,
                   double threshold = 10.0)
{
    return {PointerAction::Press, button, button, x, y, target, threshold};
}

PointerInput moveTo(double x, double y, HitTarget target = HitTarget::Scene,
                    PointerButton held = PointerButton::Left, double threshold = 10.0)
{
    return {PointerAction::Move, PointerButton::None, held, x, y, target, threshold};
}

PointerInput release(PointerButton button, double x, double y, HitTarget target,
                     double threshold = 10.0)
{
    return {PointerAction::Release, button, PointerButton::None, x, y, target, threshold};
}

PointerInput cancelInput()
{
    return {PointerAction::Cancel, PointerButton::None, PointerButton::None,
            0.0, 0.0, HitTarget::Scene, 10.0};
}

bool noEffects(const PointerEffects &effects)
{
    return !effects.cameraChanged && !effects.requestSourcePopup &&
           !effects.requestResolutionPopup;
}

bool sameComponents(const Quaternion &left, const Quaternion &right)
{
    return left.w == right.w && left.x == right.x && left.y == right.y &&
           left.z == right.z;
}

bool identityOrientation(const Quaternion &q)
{
    return q.w == 1.0 && q.x == 0.0 && q.y == 0.0 && q.z == 0.0;
}

struct Vec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Basis
{
    Vec3 x{1.0, 0.0, 0.0};
    Vec3 y{0.0, 1.0, 0.0};
    Vec3 z{0.0, 0.0, 1.0};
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

Vec3 rotateByQuaternion(const Quaternion &q, const Vec3 &v)
{
    const Vec3 axis{q.x, q.y, q.z};
    const Vec3 first = scale(cross(axis, v), 2.0);
    return add(add(v, scale(first, q.w)), cross(axis, first));
}

Basis actualBasis(const Quaternion &q)
{
    return {
        rotateByQuaternion(q, {1.0, 0.0, 0.0}),
        rotateByQuaternion(q, {0.0, 1.0, 0.0}),
        rotateByQuaternion(q, {0.0, 0.0, 1.0}),
    };
}

// Independent Rodrigues rotation-matrix oracle for one or more deltas.
Basis expectedOrbitBasis(std::initializer_list<std::pair<double, double>> deltas)
{
    Basis basis;
    for (const auto &delta : deltas) {
        const double length = std::hypot(delta.first, delta.second);
        if (!std::isfinite(length) || !(length > 0.0))
            continue;
        const Vec3 axis{delta.second / length, delta.first / length, 0.0};
        const double radians = 0.5 * length * pi / 180.0;
        const double cosine = std::cos(radians);
        const double sine = std::sin(radians);
        const auto rotate = [&](const Vec3 &v) {
            return add(add(scale(v, cosine), scale(cross(axis, v), sine)),
                       scale(axis, dot(axis, v) * (1.0 - cosine)));
        };
        basis.x = rotate(basis.x);
        basis.y = rotate(basis.y);
        basis.z = rotate(basis.z);
    }
    return basis;
}

void expectBasisNear(const Basis &actual, const Basis &expected, double tolerance,
                     const char *label, int line)
{
    expectNear(actual.x.x, expected.x.x, tolerance, label, line);
    expectNear(actual.x.y, expected.x.y, tolerance, label, line);
    expectNear(actual.x.z, expected.x.z, tolerance, label, line);
    expectNear(actual.y.x, expected.y.x, tolerance, label, line);
    expectNear(actual.y.y, expected.y.y, tolerance, label, line);
    expectNear(actual.y.z, expected.y.z, tolerance, label, line);
    expectNear(actual.z.x, expected.z.x, tolerance, label, line);
    expectNear(actual.z.y, expected.z.y, tolerance, label, line);
    expectNear(actual.z.z, expected.z.z, tolerance, label, line);
}

void expectOrbitBasis(const Quaternion &actual,
                      std::initializer_list<std::pair<double, double>> deltas,
                      double tolerance, const char *label, int line)
{
    expectBasisNear(actualBasis(actual), expectedOrbitBasis(deltas), tolerance, label, line);
}

void checkBackgroundDragReplay()
{
    InputEngine engine;
    EXPECT(identityOrientation(engine.camera().orientation));
    EXPECT(noEffects(engine.dispatch(press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene))));
    EXPECT(identityOrientation(engine.camera().orientation));

    const PointerEffects first =
        engine.dispatch(moveTo(10.0, 190.0, HitTarget::Scene));
    EXPECT(first.cameraChanged);
    EXPECT(!first.requestSourcePopup);
    EXPECT(!first.requestResolutionPopup);
    // S0 camera_background_drag after_move_1: 90 degrees around +x.
    Basis s0AfterFirst;
    s0AfterFirst.y = {0.0, 0.0, 1.0};
    s0AfterFirst.z = {0.0, -1.0, 0.0};
    expectBasisNear(actualBasis(engine.camera().orientation), s0AfterFirst,
                    orbitTolerance, "background first move", __LINE__);

    const PointerEffects second =
        engine.dispatch(moveTo(10.0, 370.0, HitTarget::Scene));
    EXPECT(second.cameraChanged);
    EXPECT(!second.requestSourcePopup);
    EXPECT(!second.requestResolutionPopup);
    // S0 camera_background_drag after_move_2: 180 degrees around +x.
    Basis s0AfterSecond;
    s0AfterSecond.y = {0.0, -1.0, 0.0};
    s0AfterSecond.z = {0.0, 0.0, -1.0};
    expectBasisNear(actualBasis(engine.camera().orientation), s0AfterSecond,
                    orbitTolerance, "background second move", __LINE__);

    // A zero-delta move during an active drag reports no camera change.
    const Quaternion beforeZeroDelta = engine.camera().orientation;
    EXPECT(noEffects(engine.dispatch(moveTo(10.0, 370.0, HitTarget::Scene))));
    EXPECT(sameComponents(engine.camera().orientation, beforeZeroDelta));

    const Quaternion beforeRelease = engine.camera().orientation;
    EXPECT(noEffects(engine.dispatch(
        release(PointerButton::Left, 10.0, 370.0, HitTarget::Scene))));
    EXPECT(sameComponents(engine.camera().orientation, beforeRelease));

    // Moves without an active left press or held left mask are ignored.
    InputEngine noPress;
    EXPECT(noEffects(noPress.dispatch(moveTo(100.0, 100.0, HitTarget::Scene))));
    EXPECT(identityOrientation(noPress.camera().orientation));

    InputEngine noMask;
    EXPECT(noEffects(noMask.dispatch(
        press(PointerButton::Left, 0.0, 0.0, HitTarget::Scene))));
    EXPECT(noEffects(noMask.dispatch(moveTo(100.0, 0.0, HitTarget::Scene,
                                            PointerButton::None))));
    EXPECT(noEffects(noMask.dispatch(moveTo(100.0, 0.0, HitTarget::Scene,
                                            PointerButton::Right))));
    EXPECT(identityOrientation(noMask.camera().orientation));
    EXPECT(noEffects(noMask.dispatch(
        release(PointerButton::Left, 100.0, 0.0, HitTarget::Scene))));
    EXPECT(noEffects(noMask.dispatch(moveTo(150.0, 0.0, HitTarget::Scene))));
    EXPECT(identityOrientation(noMask.camera().orientation));

    // Bitmask operators and a combined Left|Right held mask still orbit.
    const PointerButton both = PointerButton::Left | PointerButton::Right;
    EXPECT(chaos::interaction::hasButton(both, PointerButton::Left));
    EXPECT(chaos::interaction::hasButton(both, PointerButton::Right));
    EXPECT(!chaos::interaction::hasButton(both, PointerButton::None));
    EXPECT((both & PointerButton::Left) == PointerButton::Left);
    EXPECT((both & PointerButton::Right) == PointerButton::Right);
    EXPECT((PointerButton::Left & PointerButton::Right) == PointerButton::None);
    EXPECT((PointerButton::None | PointerButton::Left) == PointerButton::Left);

    InputEngine combined;
    EXPECT(noEffects(combined.dispatch(
        press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene))));
    const PointerEffects combinedMove =
        combined.dispatch(moveTo(30.0, 10.0, HitTarget::Scene, both));
    EXPECT(combinedMove.cameraChanged);
    expectOrbitBasis(combined.camera().orientation, {{20.0, 0.0}}, orbitTolerance,
                     "combined held mask orbit", __LINE__);
}

void checkSourceClickAndThreshold()
{
    struct ClickCase
    {
        double dx = 0.0;
        double dy = 0.0;
        bool hitSource = false;
    };
    // S0 source_click_and_bounds: Qt owns the live 24x24 hit box; these pure
    // cases exercise supplied HitTarget values for the inclusive +/-12 box and
    // off-target +/-13 positions.
    const std::array<ClickCase, 6> clickCases{{
        {0.0, 0.0, true},
        {11.0, 0.0, true},
        {12.0, 0.0, true},
        {-12.0, 0.0, true},
        {13.0, 0.0, false},
        {-13.0, 0.0, false},
    }};
    for (const ClickCase &click : clickCases) {
        InputEngine engine;
        const double x = 480.0 + click.dx;
        const double y = 320.0 + click.dy;
        const HitTarget target = click.hitSource ? HitTarget::Source : HitTarget::Scene;
        EXPECT(noEffects(engine.dispatch(
            press(PointerButton::Left, x, y, target))));
        const PointerEffects effects = engine.dispatch(
            release(PointerButton::Left, x, y, target));
        EXPECT(effects.requestSourcePopup == click.hitSource);
        EXPECT(!effects.cameraChanged);
        EXPECT(!effects.requestResolutionPopup);
        EXPECT(identityOrientation(engine.camera().orientation));
    }

    // Below-threshold source move keeps the click intent and emits no orbit.
    InputEngine below;
    EXPECT(noEffects(below.dispatch(
        press(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
    EXPECT(noEffects(below.dispatch(
        moveTo(485.0, 320.0, HitTarget::Source, PointerButton::Left))));
    EXPECT(identityOrientation(below.camera().orientation));
    const PointerEffects belowRelease = below.dispatch(
        release(PointerButton::Left, 485.0, 320.0, HitTarget::Source));
    EXPECT(belowRelease.requestSourcePopup);
    EXPECT(!belowRelease.cameraChanged);
    EXPECT(!belowRelease.requestResolutionPopup);
    EXPECT(identityOrientation(below.camera().orientation));

    // Off-target release and press off source suppress the source popup.
    InputEngine offTarget;
    offTarget.dispatch(press(PointerButton::Left, 480.0, 320.0, HitTarget::Source));
    const PointerEffects offRelease = offTarget.dispatch(
        release(PointerButton::Left, 485.0, 320.0, HitTarget::Scene));
    EXPECT(noEffects(offRelease));
    EXPECT(identityOrientation(offTarget.camera().orientation));

    InputEngine pressOffSource;
    pressOffSource.dispatch(press(PointerButton::Left, 480.0, 320.0, HitTarget::Scene));
    const PointerEffects offPressRelease = pressOffSource.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Source));
    EXPECT(noEffects(offPressRelease));

    // At the threshold the source drag orbits with the full delta and
    // suppresses the popup even when the release hits the source.
    InputEngine atThreshold;
    atThreshold.dispatch(press(PointerButton::Left, 480.0, 320.0, HitTarget::Source));
    const PointerEffects atCrossing = atThreshold.dispatch(
        moveTo(490.0, 320.0, HitTarget::Source, PointerButton::Left));
    EXPECT(atCrossing.cameraChanged);
    EXPECT(!atCrossing.requestSourcePopup);
    EXPECT(!atCrossing.requestResolutionPopup);
    // S0 source_drag_threshold at_threshold: expected axis values from the
    // S0 fixture (5 degrees around +y).
    Basis s0AtThreshold;
    s0AtThreshold.x = {0.996194698092, 0.0, -0.087155742748};
    s0AtThreshold.z = {0.087155742748, 0.0, 0.996194698092};
    expectBasisNear(actualBasis(atThreshold.camera().orientation), s0AtThreshold,
                    orbitTolerance, "S0 at-threshold orbit", __LINE__);
    const PointerEffects atRelease = atThreshold.dispatch(
        release(PointerButton::Left, 490.0, 320.0, HitTarget::Source));
    EXPECT(noEffects(atRelease));

    // Beyond the threshold keeps matching S0 and suppresses the popup.
    InputEngine beyond;
    beyond.dispatch(press(PointerButton::Left, 480.0, 320.0, HitTarget::Source));
    const PointerEffects beyondCrossing = beyond.dispatch(
        moveTo(510.0, 320.0, HitTarget::Source, PointerButton::Left));
    EXPECT(beyondCrossing.cameraChanged);
    EXPECT(!beyondCrossing.requestSourcePopup);
    Basis s0Beyond;
    s0Beyond.x = {0.965925826289, 0.0, -0.258819045103};
    s0Beyond.z = {0.258819045103, 0.0, 0.965925826289};
    expectBasisNear(actualBasis(beyond.camera().orientation), s0Beyond,
                    orbitTolerance, "S0 beyond-threshold orbit", __LINE__);
    EXPECT(noEffects(beyond.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));

    // A release exactly at the threshold without an intervening move also
    // suppresses the popup and does not orbit.
    InputEngine releaseAtThreshold;
    releaseAtThreshold.dispatch(
        press(PointerButton::Left, 480.0, 320.0, HitTarget::Source));
    EXPECT(noEffects(releaseAtThreshold.dispatch(
        release(PointerButton::Left, 490.0, 320.0, HitTarget::Source))));
    EXPECT(identityOrientation(releaseAtThreshold.camera().orientation));

    // Supplied non-default drag thresholds 50 and 4: below keeps the click
    // intent, at the threshold orbits and suppresses the popup.
    const auto checkCustomThreshold = [](double threshold) {
        InputEngine below;
        below.dispatch(press(PointerButton::Left, 100.0, 100.0, HitTarget::Source,
                             threshold));
        EXPECT(noEffects(below.dispatch(moveTo(100.0 + threshold - 1.0, 100.0,
                                               HitTarget::Source, PointerButton::Left,
                                               threshold))));
        EXPECT(identityOrientation(below.camera().orientation));
        const PointerEffects belowRelease = below.dispatch(
            release(PointerButton::Left, 100.0 + threshold - 1.0, 100.0,
                    HitTarget::Source, threshold));
        EXPECT(belowRelease.requestSourcePopup);
        EXPECT(identityOrientation(below.camera().orientation));

        InputEngine at;
        at.dispatch(press(PointerButton::Left, 100.0, 100.0, HitTarget::Source,
                          threshold));
        const PointerEffects crossing = at.dispatch(
            moveTo(100.0 + threshold, 100.0, HitTarget::Source,
                   PointerButton::Left, threshold));
        EXPECT(crossing.cameraChanged);
        EXPECT(!crossing.requestSourcePopup);
        expectOrbitBasis(at.camera().orientation, {{threshold, 0.0}},
                         orbitTolerance, "custom-threshold orbit", __LINE__);
        EXPECT(noEffects(at.dispatch(release(PointerButton::Left,
                                              100.0 + threshold, 100.0,
                                              HitTarget::Source, threshold))));
    };
    checkCustomThreshold(50.0);
    checkCustomThreshold(4.0);

    // Diagonal drags use the supplied Manhattan threshold, not Euclidean
    // distance: (5,4) is 9 below threshold 10; (6,4) is exactly 10 even though
    // its Euclidean length is ~7.2.
    InputEngine diagonalBelow;
    diagonalBelow.dispatch(
        press(PointerButton::Left, 100.0, 100.0, HitTarget::Source));
    EXPECT(noEffects(diagonalBelow.dispatch(
        moveTo(105.0, 104.0, HitTarget::Source, PointerButton::Left))));
    EXPECT(identityOrientation(diagonalBelow.camera().orientation));
    const PointerEffects diagonalBelowRelease = diagonalBelow.dispatch(
        release(PointerButton::Left, 105.0, 104.0, HitTarget::Source));
    EXPECT(diagonalBelowRelease.requestSourcePopup);
    EXPECT(identityOrientation(diagonalBelow.camera().orientation));

    InputEngine diagonalAt;
    diagonalAt.dispatch(
        press(PointerButton::Left, 100.0, 100.0, HitTarget::Source));
    const PointerEffects diagonalCrossing = diagonalAt.dispatch(
        moveTo(106.0, 104.0, HitTarget::Source, PointerButton::Left));
    EXPECT(diagonalCrossing.cameraChanged);
    EXPECT(!diagonalCrossing.requestSourcePopup);
    expectOrbitBasis(diagonalAt.camera().orientation, {{6.0, 4.0}},
                     orbitTolerance, "diagonal Manhattan orbit", __LINE__);
    EXPECT(noEffects(diagonalAt.dispatch(
        release(PointerButton::Left, 106.0, 104.0, HitTarget::Source))));

    // Negative-axis and sign-mixed drags pin the absolute Manhattan metric.
    InputEngine negativeBelow;
    negativeBelow.dispatch(press(PointerButton::Left, 100.0, 100.0, HitTarget::Source));
    EXPECT(noEffects(negativeBelow.dispatch(
        moveTo(95.0, 100.0, HitTarget::Source, PointerButton::Left))));
    EXPECT(negativeBelow.dispatch(release(PointerButton::Left, 95.0, 100.0,
                                          HitTarget::Source)).requestSourcePopup);
    EXPECT(identityOrientation(negativeBelow.camera().orientation));

    InputEngine negativeMixedBelow;
    negativeMixedBelow.dispatch(press(PointerButton::Left, 100.0, 100.0, HitTarget::Source));
    EXPECT(noEffects(negativeMixedBelow.dispatch(
        moveTo(104.0, 95.0, HitTarget::Source, PointerButton::Left))));
    EXPECT(negativeMixedBelow.dispatch(release(PointerButton::Left, 104.0, 95.0,
                                               HitTarget::Source)).requestSourcePopup);
    EXPECT(identityOrientation(negativeMixedBelow.camera().orientation));

    InputEngine negativeDrag;
    negativeDrag.dispatch(press(PointerButton::Left, 100.0, 100.0, HitTarget::Source));
    const PointerEffects negativeCrossing = negativeDrag.dispatch(
        moveTo(85.0, 100.0, HitTarget::Source, PointerButton::Left));
    EXPECT(negativeCrossing.cameraChanged);
    EXPECT(!negativeCrossing.requestSourcePopup);
    expectOrbitBasis(negativeDrag.camera().orientation, {{-15.0, 0.0}},
                     orbitTolerance, "negative-axis Manhattan orbit", __LINE__);
    EXPECT(noEffects(negativeDrag.dispatch(
        release(PointerButton::Left, 85.0, 100.0, HitTarget::Source))));

    InputEngine negativeMixedDrag;
    negativeMixedDrag.dispatch(press(PointerButton::Left, 100.0, 100.0, HitTarget::Source));
    const PointerEffects negativeMixedCrossing = negativeMixedDrag.dispatch(
        moveTo(93.0, 107.0, HitTarget::Source, PointerButton::Left));
    EXPECT(negativeMixedCrossing.cameraChanged);
    EXPECT(!negativeMixedCrossing.requestSourcePopup);
    expectOrbitBasis(negativeMixedDrag.camera().orientation, {{-7.0, 7.0}},
                     orbitTolerance, "sign-mixed Manhattan orbit", __LINE__);
    EXPECT(noEffects(negativeMixedDrag.dispatch(
        release(PointerButton::Left, 93.0, 107.0, HitTarget::Source))));

    InputEngine negativeReleaseAtThreshold;
    negativeReleaseAtThreshold.dispatch(
        press(PointerButton::Left, 100.0, 100.0, HitTarget::Source));
    EXPECT(noEffects(negativeReleaseAtThreshold.dispatch(
        release(PointerButton::Left, 90.0, 100.0, HitTarget::Source))));
    EXPECT(identityOrientation(negativeReleaseAtThreshold.camera().orientation));
}

void checkSourceDragAnchor()
{
    InputEngine engine;
    EXPECT(noEffects(engine.dispatch(
        press(PointerButton::Left, 100.0, 100.0, HitTarget::Source))));
    EXPECT(noEffects(engine.dispatch(
        moveTo(102.0, 100.0, HitTarget::Source, PointerButton::Left))));
    EXPECT(noEffects(engine.dispatch(
        moveTo(104.0, 100.0, HitTarget::Source, PointerButton::Left))));
    EXPECT(identityOrientation(engine.camera().orientation));

    // Crossing the threshold applies the full press-to-current delta (12 px).
    const PointerEffects crossing = engine.dispatch(
        moveTo(112.0, 100.0, HitTarget::Source, PointerButton::Left));
    EXPECT(crossing.cameraChanged);
    EXPECT(!crossing.requestSourcePopup);
    expectOrbitBasis(engine.camera().orientation, {{12.0, 0.0}}, orbitTolerance,
                     "anchor crossing orbit", __LINE__);

    // Later moves are incremental (8 px), composing to 20 px of rotation.
    const PointerEffects incremental = engine.dispatch(
        moveTo(120.0, 100.0, HitTarget::Source, PointerButton::Left));
    EXPECT(incremental.cameraChanged);
    expectOrbitBasis(engine.camera().orientation,
                     {{12.0, 0.0}, {8.0, 0.0}}, orbitTolerance,
                     "anchor incremental orbit", __LINE__);

    const Quaternion afterDrag = engine.camera().orientation;
    const PointerEffects dragRelease = engine.dispatch(
        release(PointerButton::Left, 120.0, 100.0, HitTarget::Source));
    EXPECT(noEffects(dragRelease));
    EXPECT(sameComponents(engine.camera().orientation, afterDrag));
}

void checkCancellation()
{
    InputEngine idle;
    EXPECT(noEffects(idle.dispatch(cancelInput())));
    EXPECT(identityOrientation(idle.camera().orientation));

    InputEngine pendingClick;
    EXPECT(noEffects(pendingClick.dispatch(
        press(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
    EXPECT(noEffects(pendingClick.dispatch(cancelInput())));
    EXPECT(noEffects(pendingClick.dispatch(moveTo(500.0, 320.0, HitTarget::Scene))));
    EXPECT(noEffects(pendingClick.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
    EXPECT(identityOrientation(pendingClick.camera().orientation));

    InputEngine activeDrag;
    activeDrag.dispatch(press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene));
    const PointerEffects orbit =
        activeDrag.dispatch(moveTo(40.0, 10.0, HitTarget::Scene));
    EXPECT(orbit.cameraChanged);
    const Quaternion beforeCancel = activeDrag.camera().orientation;
    EXPECT(noEffects(activeDrag.dispatch(cancelInput())));
    EXPECT(sameComponents(activeDrag.camera().orientation, beforeCancel));
    EXPECT(noEffects(activeDrag.dispatch(moveTo(100.0, 100.0, HitTarget::Scene))));
    EXPECT(sameComponents(activeDrag.camera().orientation, beforeCancel));
    EXPECT(noEffects(activeDrag.dispatch(
        release(PointerButton::Left, 10.0, 10.0, HitTarget::Source))));
    EXPECT(sameComponents(activeDrag.camera().orientation, beforeCancel));

    // A fresh source click and background drag work after Cancel.
    EXPECT(noEffects(activeDrag.dispatch(
        press(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
    EXPECT(activeDrag.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Source)).requestSourcePopup);
    EXPECT(noEffects(activeDrag.dispatch(
        press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene))));
    EXPECT(activeDrag.dispatch(moveTo(30.0, 10.0, HitTarget::Scene)).cameraChanged);
}

void checkRightPressAndOverlay()
{
    InputEngine engine;
    const PointerEffects sceneRight =
        engine.dispatch(press(PointerButton::Right, 100.0, 100.0, HitTarget::Scene));
    EXPECT(sceneRight.requestResolutionPopup);
    EXPECT(!sceneRight.cameraChanged);
    EXPECT(!sceneRight.requestSourcePopup);
    EXPECT(identityOrientation(engine.camera().orientation));
    EXPECT(noEffects(engine.dispatch(
        release(PointerButton::Right, 100.0, 100.0, HitTarget::Scene))));

    const PointerEffects sourceRight =
        engine.dispatch(press(PointerButton::Right, 480.0, 320.0, HitTarget::Source));
    EXPECT(sourceRight.requestResolutionPopup);
    EXPECT(!sourceRight.cameraChanged);
    EXPECT(!sourceRight.requestSourcePopup);
    EXPECT(identityOrientation(engine.camera().orientation));
    EXPECT(noEffects(engine.dispatch(
        release(PointerButton::Right, 480.0, 320.0, HitTarget::Source))));

    InputEngine overlay;
    EXPECT(noEffects(overlay.dispatch(
        press(PointerButton::Right, 50.0, 50.0, HitTarget::Overlay))));
    EXPECT(noEffects(overlay.dispatch(
        release(PointerButton::Right, 50.0, 50.0, HitTarget::Overlay))));
    EXPECT(noEffects(overlay.dispatch(
        press(PointerButton::Left, 50.0, 50.0, HitTarget::Overlay))));
    EXPECT(noEffects(overlay.dispatch(
        moveTo(120.0, 120.0, HitTarget::Overlay))));
    EXPECT(noEffects(overlay.dispatch(
        release(PointerButton::Left, 50.0, 50.0, HitTarget::Overlay))));
    // The ignored overlay press did not start a left gesture.
    EXPECT(noEffects(overlay.dispatch(moveTo(120.0, 120.0, HitTarget::Scene))));
    EXPECT(identityOrientation(overlay.camera().orientation));

    // A source press followed by a Left release over Overlay consumes the
    // pending click and clears the left gesture; later moves/releases do
    // nothing and emit no orbit or popup.
    InputEngine overlayRelease;
    EXPECT(noEffects(overlayRelease.dispatch(
        press(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
    EXPECT(noEffects(overlayRelease.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Overlay))));
    EXPECT(noEffects(overlayRelease.dispatch(
        moveTo(520.0, 320.0, HitTarget::Scene, PointerButton::Left))));
    EXPECT(noEffects(overlayRelease.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
    EXPECT(identityOrientation(overlayRelease.camera().orientation));
    // A fresh source click works after the overlay release reset.
    EXPECT(noEffects(overlayRelease.dispatch(
        press(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
    EXPECT(overlayRelease.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Source)).requestSourcePopup);

    // Releasing an active drag over Overlay also clears it so later moves do
    // not keep orbiting.
    InputEngine overlayDragRelease;
    overlayDragRelease.dispatch(
        press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene));
    EXPECT(overlayDragRelease.dispatch(
        moveTo(40.0, 10.0, HitTarget::Scene)).cameraChanged);
    const Quaternion afterOrbit = overlayDragRelease.camera().orientation;
    EXPECT(noEffects(overlayDragRelease.dispatch(
        release(PointerButton::Left, 40.0, 10.0, HitTarget::Overlay))));
    EXPECT(noEffects(overlayDragRelease.dispatch(
        moveTo(90.0, 10.0, HitTarget::Scene, PointerButton::Left))));
    EXPECT(noEffects(overlayDragRelease.dispatch(
        release(PointerButton::Left, 90.0, 10.0, HitTarget::Source))));
    EXPECT(sameComponents(overlayDragRelease.camera().orientation, afterOrbit));
    // Fresh drag and wheel input work after clearing the overlay release.
    EXPECT(noEffects(overlayDragRelease.dispatch(
        press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene))));
    EXPECT(overlayDragRelease.dispatch(
        moveTo(30.0, 10.0, HitTarget::Scene)).cameraChanged);
    EXPECT(overlayDragRelease.dispatchWheel(WheelInput{0.0, 120.0, 0.0, 0.0}));

    // Combined changedButton masks exercise both button bits consistently.
    InputEngine combinedChanged;
    const PointerButton both = PointerButton::Left | PointerButton::Right;
    const PointerEffects combinedPress = combinedChanged.dispatch(
        press(both, 10.0, 10.0, HitTarget::Scene));
    EXPECT(combinedPress.requestResolutionPopup);
    EXPECT(!combinedPress.cameraChanged);
    EXPECT(combinedChanged.dispatch(
        moveTo(30.0, 10.0, HitTarget::Scene)).cameraChanged);
    EXPECT(noEffects(combinedChanged.dispatch(
        release(both, 30.0, 10.0, HitTarget::Scene))));
    EXPECT(noEffects(combinedChanged.dispatch(
        moveTo(60.0, 10.0, HitTarget::Scene, PointerButton::Left))));

    InputEngine combinedOverlay;
    combinedOverlay.dispatch(press(PointerButton::Left, 480.0, 320.0, HitTarget::Source));
    EXPECT(noEffects(combinedOverlay.dispatch(
        release(both, 480.0, 320.0, HitTarget::Overlay))));
    EXPECT(noEffects(combinedOverlay.dispatch(
        moveTo(520.0, 320.0, HitTarget::Scene, PointerButton::Left))));
    EXPECT(noEffects(combinedOverlay.dispatch(
        release(PointerButton::Left, 480.0, 320.0, HitTarget::Source))));
}

void checkGestureStateTransitions()
{
    // A second Left press replaces the active drag anchor.
    InputEngine repress;
    EXPECT(noEffects(repress.dispatch(
        press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene))));
    EXPECT(repress.dispatch(moveTo(30.0, 10.0, HitTarget::Scene)).cameraChanged);
    EXPECT(noEffects(repress.dispatch(
        press(PointerButton::Left, 100.0, 100.0, HitTarget::Scene))));
    EXPECT(repress.dispatch(moveTo(110.0, 100.0, HitTarget::Scene)).cameraChanged);
    expectOrbitBasis(repress.camera().orientation, {{20.0, 0.0}, {10.0, 0.0}},
                     orbitTolerance, "re-press anchor replacement", __LINE__);
    EXPECT(noEffects(repress.dispatch(
        release(PointerButton::Left, 110.0, 100.0, HitTarget::Scene))));

    // A Right press during an active drag requests resolution without
    // disturbing the left drag anchor.
    InputEngine rightDuringDrag;
    rightDuringDrag.dispatch(press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene));
    EXPECT(rightDuringDrag.dispatch(moveTo(30.0, 10.0, HitTarget::Scene)).cameraChanged);
    const PointerEffects right = rightDuringDrag.dispatch(
        press(PointerButton::Right, 50.0, 50.0, HitTarget::Scene));
    EXPECT(right.requestResolutionPopup);
    EXPECT(!right.cameraChanged);
    EXPECT(!right.requestSourcePopup);
    EXPECT(rightDuringDrag.dispatch(moveTo(40.0, 10.0, HitTarget::Scene)).cameraChanged);
    expectOrbitBasis(rightDuringDrag.camera().orientation, {{20.0, 0.0}, {10.0, 0.0}},
                     orbitTolerance, "right press during drag", __LINE__);
    EXPECT(noEffects(rightDuringDrag.dispatch(
        release(PointerButton::Right, 50.0, 50.0, HitTarget::Scene))));
    EXPECT(noEffects(rightDuringDrag.dispatch(
        release(PointerButton::Left, 40.0, 10.0, HitTarget::Scene))));

    // Wheel zoom during an active drag leaves the left gesture intact.
    InputEngine wheelDuringDrag;
    wheelDuringDrag.dispatch(press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene));
    EXPECT(wheelDuringDrag.dispatch(moveTo(30.0, 10.0, HitTarget::Scene)).cameraChanged);
    const Quaternion dragOrientation = wheelDuringDrag.camera().orientation;
    EXPECT(wheelDuringDrag.dispatchWheel(WheelInput{0.0, 120.0, 0.0, 0.0}));
    EXPECT(wheelDuringDrag.camera().log2Zoom > 0.0);
    EXPECT(sameComponents(wheelDuringDrag.camera().orientation, dragOrientation));
    EXPECT(wheelDuringDrag.dispatch(moveTo(40.0, 10.0, HitTarget::Scene)).cameraChanged);
    expectOrbitBasis(wheelDuringDrag.camera().orientation, {{20.0, 0.0}, {10.0, 0.0}},
                     orbitTolerance, "wheel during drag", __LINE__);
    EXPECT(wheelDuringDrag.camera().log2Zoom > 0.0);
}

RunPhase toPhase(fixtures::FixtureRunPhase phase)
{
    switch (phase) {
    case fixtures::FixtureRunPhase::Stopped:
        return RunPhase::Stopped;
    case fixtures::FixtureRunPhase::Running:
        return RunPhase::Running;
    case fixtures::FixtureRunPhase::Paused:
        return RunPhase::Paused;
    case fixtures::FixtureRunPhase::Held:
        return RunPhase::Held;
    }
    return RunPhase::Stopped;
}

Outcome toOutcome(fixtures::FixtureOutcome outcome)
{
    switch (outcome) {
    case fixtures::FixtureOutcome::Applied:
        return Outcome::Applied;
    case fixtures::FixtureOutcome::Unchanged:
        return Outcome::Unchanged;
    case fixtures::FixtureOutcome::Rejected:
        return Outcome::Rejected;
    }
    return Outcome::Rejected;
}

bool sameSnapshot(const Snapshot &left, const Snapshot &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame ||
        left.av != right.av || left.resolution != right.resolution ||
        left.alternating != right.alternating ||
        left.sourcePhase != right.sourcePhase || left.sourceX != right.sourceX ||
        left.waves.size() != right.waves.size())
        return false;
    for (std::size_t i = 0; i < left.waves.size(); ++i) {
        const auto &a = left.waves[i];
        const auto &b = right.waves[i];
        if (a.emission != b.emission || a.centerX != b.centerX ||
            a.radius != b.radius || a.resolution != b.resolution ||
            a.emissionTime != b.emissionTime)
            return false;
    }
    return true;
}

void expectFixtureState(const Snapshot &snapshot, const fixtures::SnapshotExpectation &expected)
{
    EXPECT(snapshot.runId == expected.runId);
    EXPECT(snapshot.revision == expected.revision);
    EXPECT(snapshot.phase == toPhase(expected.phase));
    EXPECT(snapshot.frame == expected.frame);
    EXPECT(snapshot.av == expected.av);
    EXPECT(snapshot.resolution == expected.resolution);
    EXPECT(snapshot.alternating == expected.alternating);
    EXPECT(snapshot.sourcePhase ==
           (expected.sourcePhase == fixtures::FixtureSourcePhase::Visible
                ? SourcePhase::Visible
                : SourcePhase::Complementary));
    EXPECT_NEAR(snapshot.sourceX, expected.sourceX, 1e-12);
    EXPECT(snapshot.waves.size() == expected.waveCount);
}

void applyTraceStep(Simulation &simulation, const fixtures::ReferenceStep &step)
{
    ApplyResult result;
    if (step.label == "Start")
        result = simulation.apply(Command::start());
    else if (step.label == "Advance(60)")
        result = simulation.advance(60);
    else if (step.label == "Advance(1)")
        result = simulation.advance(1);
    else if (step.label == "Pause")
        result = simulation.apply(Command::pause());
    else if (step.label == "SetAv(1)")
        result = simulation.apply(Command::setAv(1.0));
    else if (step.label == "SetResolution(5)")
        result = simulation.apply(Command::setResolution(5));
    else if (step.label == "Resume")
        result = simulation.apply(Command::resume());
    else if (step.label == "Advance(539)")
        result = simulation.advance(539);
    else
        EXPECT(false);

    EXPECT(result.outcome == toOutcome(step.outcome));
    EXPECT(result.reason.empty());
    EXPECT(result.revision == step.state.revision);
}

void exercisePhaseIsolation(Simulation &simulation, InputEngine &engine)
{
    const Snapshot before = simulation.snapshot();
    const Quaternion orientationBefore = engine.camera().orientation;
    const double zoomBefore = engine.camera().log2Zoom;

    // Gesture orbit.
    EXPECT(noEffects(engine.dispatch(
        press(PointerButton::Left, 10.0, 10.0, HitTarget::Scene))));
    const PointerEffects drag =
        engine.dispatch(moveTo(20.0, 10.0, HitTarget::Scene));
    EXPECT(drag.cameraChanged);
    EXPECT(!drag.requestSourcePopup);
    EXPECT(!drag.requestResolutionPopup);
    EXPECT(!sameComponents(engine.camera().orientation, orientationBefore));
    EXPECT(noEffects(engine.dispatch(
        release(PointerButton::Left, 20.0, 10.0, HitTarget::Scene))));

    // Source click and right press intents.
    EXPECT(noEffects(engine.dispatch(
        press(PointerButton::Left, 200.0, 200.0, HitTarget::Source))));
    const PointerEffects click = engine.dispatch(
        release(PointerButton::Left, 200.0, 200.0, HitTarget::Source));
    EXPECT(click.requestSourcePopup);
    EXPECT(!click.cameraChanged);
    const PointerEffects resolution = engine.dispatch(
        press(PointerButton::Right, 200.0, 200.0, HitTarget::Source));
    EXPECT(resolution.requestResolutionPopup);
    EXPECT(!resolution.cameraChanged);
    EXPECT(noEffects(engine.dispatch(
        release(PointerButton::Right, 200.0, 200.0, HitTarget::Source))));

    // Wheel angle, pixel fallback and zero no-op.
    EXPECT(engine.dispatchWheel(WheelInput{0.0, 120.0, 0.0, 0.0}));
    EXPECT(engine.camera().log2Zoom > zoomBefore);
    EXPECT(engine.dispatchWheel(WheelInput{0.0, 0.0, 0.0, 10.0}));
    const double zoomAfter = engine.camera().log2Zoom;
    const Quaternion orientationAfter = engine.camera().orientation;
    EXPECT(!engine.dispatchWheel(WheelInput{}));
    EXPECT(engine.camera().log2Zoom == zoomAfter);
    EXPECT(sameComponents(engine.camera().orientation, orientationAfter));
    EXPECT(noEffects(engine.dispatch(moveTo(30.0, 30.0, HitTarget::Scene,
                                            PointerButton::None))));

    const Snapshot after = simulation.snapshot();
    EXPECT(sameSnapshot(before, after));
    EXPECT(after.revision == before.revision);
    EXPECT(after.frame == before.frame);
    EXPECT(after.phase == before.phase);
}

void checkPhaseIsolationWithS4Fixtures()
{
    auto created = Simulation::create(
        SimulationConfig{fixtures::referenceResolution, fixtures::referenceAlternating},
        fixtures::referenceAv);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);
    InputEngine engine;

    const auto &initial = fixtures::referenceInitial;
    expectFixtureState(simulation.snapshot(), initial);
    EXPECT(simulation.snapshot().phase == RunPhase::Stopped);
    const Snapshot initialBefore = simulation.snapshot();
    exercisePhaseIsolation(simulation, engine);
    EXPECT(sameSnapshot(initialBefore, simulation.snapshot()));

    bool sawRunning = false;
    bool sawPaused = false;
    bool sawHeld = false;
    for (const auto &step : fixtures::referenceTrace) {
        applyTraceStep(simulation, step);
        expectFixtureState(simulation.snapshot(), step.state);
        if (step.state.phase == fixtures::FixtureRunPhase::Running)
            sawRunning = true;
        else if (step.state.phase == fixtures::FixtureRunPhase::Paused)
            sawPaused = true;
        else if (step.state.phase == fixtures::FixtureRunPhase::Held)
            sawHeld = true;
        const Snapshot beforeExercise = simulation.snapshot();
        exercisePhaseIsolation(simulation, engine);
        EXPECT(sameSnapshot(beforeExercise, simulation.snapshot()));
    }
    EXPECT(sawRunning);
    EXPECT(sawPaused);
    EXPECT(sawHeld);
    EXPECT(simulation.snapshot().phase == RunPhase::Held);
    EXPECT(simulation.snapshot().frame == 600);
    EXPECT(simulation.snapshot().revision == fixtures::referenceTrace.back().state.revision);
}

} // namespace

int main()
{
    checkBackgroundDragReplay();
    checkSourceClickAndThreshold();
    checkSourceDragAnchor();
    checkCancellation();
    checkRightPressAndOverlay();
    checkGestureStateTransitions();
    checkPhaseIsolationWithS4Fixtures();

    if (failures != 0) {
        std::cerr << failures << " input check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "input-test: all checks passed\n";
    return EXIT_SUCCESS;
}
