// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"
#include "emission.h"
#include "gui/session-driver.h"
#include "run-controls.h"
#include "space-view.h"

#include <QAbstractButton>
#include <QApplication>
#include <QChronoTimer>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QSignalSpy>
#include <QSlider>
#include <QTest>
#include <QToolButton>
#include <QWheelEvent>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace {

using chaos::interaction::Quaternion;
using chaos::interaction::RunPhase;
using chaos::interaction::Session;
using chaos::interaction::SessionInput;
using chaos::interaction::SessionOutcome;

constexpr const char *dropConfig =
    "frame_handling = \"drop\"\n"
    "resolution = 2\n"
    "preview_count = 4\n"
    "alternating_existence = true\n"
    "visible_phase_duration = 1\n"
    "imperceptible_phase_duration = 1\n"
    "complementary_display = false\n";

const QColor approvedTurquoise(0x40, 0xE0, 0xD0);
const QColor approvedCoral(0xFF, 0x52, 0x63);

std::chrono::nanoseconds secondsNs(double seconds)
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double>(seconds));
}

std::optional<Session> openSession(std::string_view bytes)
{
    auto opened = Session::open(bytes, false);
    if (!opened.session)
        return std::nullopt;
    return std::move(*opened.session);
}

bool setStoppedAv(Session &session, double av)
{
    return session.dispatch(SessionInput::setAv(av), std::chrono::nanoseconds{0}).outcome ==
           SessionOutcome::Applied;
}

bool runDropTo(Session &session, double seconds, bool pause)
{
    const auto started = session.dispatch(SessionInput::toggle(), std::chrono::nanoseconds{0});
    if (started.outcome != SessionOutcome::Applied || !started.effects.wakeToken)
        return false;
    session.wake(*started.effects.wakeToken, secondsNs(seconds));
    if (!pause)
        return true;
    return session.dispatch(SessionInput::toggle(), secondsNs(seconds)).outcome ==
           SessionOutcome::Applied;
}

class AttachedSession
{
public:
    template <typename Present>
    AttachedSession(SpaceView &view, Session session, Present present)
        : view_(view)
    {
        driver_ = std::make_unique<SessionDriver>(std::move(session), std::move(present));
        view_.attachSession(driver_.get());
    }

    ~AttachedSession() { view_.attachSession(nullptr); }
    SessionDriver &driver() { return *driver_; }

private:
    SpaceView &view_;
    std::unique_ptr<SessionDriver> driver_;
};

bool sendWheel(SpaceView &view, QPoint angle, QPoint pixel = {})
{
    const QPoint pos = view.rect().center();
    QWheelEvent event(pos, view.mapToGlobal(pos), pixel, angle, Qt::NoButton,
                      Qt::NoModifier, Qt::ScrollUpdate, false);
    QApplication::sendEvent(&view, &event);
    return event.isAccepted();
}

struct Vec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

Vec3 cross(const Vec3 &a, const Vec3 &b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 scaled(const Vec3 &v, double factor)
{
    return {v.x * factor, v.y * factor, v.z * factor};
}

Vec3 add(const Vec3 &a, const Vec3 &b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 normalized(Vec3 v)
{
    const double length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return length > 0.0 ? scaled(v, 1.0 / length) : Vec3{};
}

Vec3 rotate(const Quaternion &q, const Vec3 &v)
{
    const Vec3 u{q.x, q.y, q.z};
    const Vec3 t = scaled(cross(u, v), 2.0);
    return add(add(v, scaled(t, q.w)), cross(u, t));
}

QPointF independentProject(const QSize &size, double dpr, const Quaternion &q,
                           double log2Zoom, const Vec3 &world)
{
    const double pixelsPerUnit = 60.0 * std::exp2(log2Zoom) / dpr;
    const Vec3 view = rotate(q, world);
    return QPointF(size.width() / 2.0 + view.x * pixelsPerUnit,
                   size.height() / 2.0 - view.y * pixelsPerUnit);
}

QColor pixelAt(const QImage &image, const QPointF &logical)
{
    const double scale = image.devicePixelRatio();
    return image.pixelColor(qRound(logical.x() * scale), qRound(logical.y() * scale));
}

QColor pixelAt(SpaceView &view, const QPointF &logical)
{
    return pixelAt(view.grab().toImage(), logical);
}

QColor expectedLitShellPixel(const QPointF &screenCenter, double radiusLogical,
                             const Vec3 &worldCenter, const Quaternion &orientation,
                             const QPointF &sampleLogical, const QColor &color)
{
    const double dx = sampleLogical.x() - screenCenter.x();
    const double dy = sampleLogical.y() - screenCenter.y();
    const double nx = dx / radiusLogical;
    const double ny = -dy / radiusLogical;
    const double nz = std::sqrt(std::max(0.0, 1.0 - nx * nx - ny * ny));
    const Vec3 lightWorld = normalized({4.0 - worldCenter.x, 6.0 - worldCenter.y,
                                        8.0 - worldCenter.z});
    const Vec3 light = rotate(orientation, lightWorld);
    const double cosine = std::max(-1.0, std::min(1.0, nx * light.x + ny * light.y + nz * light.z));
    const double shade = 1.0 - 0.36 + 0.36 * cosine;
    const double alpha = 51.0 / 255.0;
    const QColor background(3, 5, 12);
    const auto blend = [&](int foreground, int base) {
        return qRound((foreground * shade) * alpha + base * (1.0 - alpha));
    };
    return QColor(blend(color.red(), background.red()),
                  blend(color.green(), background.green()),
                  blend(color.blue(), background.blue()));
}

bool nearColor(const QColor &actual, const QColor &expected, int tolerance)
{
    return std::abs(actual.red() - expected.red()) <= tolerance &&
           std::abs(actual.green() - expected.green()) <= tolerance &&
           std::abs(actual.blue() - expected.blue()) <= tolerance;
}

bool checkOrthographicFrame(const SpaceView &view, const Quaternion &orientation,
                            double log2Zoom)
{
    const auto scene = view.frame();
    if (!scene || scene->shadowsEnabled ||
        scene->lightPositionWorld != QVector3D(4.0f, 6.0f, 8.0f))
        return false;
    const QQuaternion quaternion(static_cast<float>(orientation.w),
                                 static_cast<float>(orientation.x),
                                 static_cast<float>(orientation.y),
                                 static_cast<float>(orientation.z));
    for (const QVector3D &basis : {QVector3D(1, 0, 0), QVector3D(0, 1, 0),
                                   QVector3D(0, 0, 1)}) {
        const QVector3D actual = scene->worldToView.mapVector(basis);
        const QVector3D expected = quaternion.rotatedVector(basis);
        if ((actual - expected).length() > 1e-4f)
            return false;
    }
    const auto projected = [&](const QVector3D &world) {
        const QVector3D ndc = (scene->projection * scene->worldToView).map(world);
        return QPointF((1.0 + ndc.x()) * view.width() / 2.0,
                       (1.0 - ndc.y()) * view.height() / 2.0);
    };
    const double dpr = view.devicePixelRatioF();
    for (const Vec3 &world : {Vec3{0.0, 0.0, 0.0}, Vec3{1.0, 2.0, 0.0},
                              Vec3{-3.0, 1.5, 0.0}}) {
        const QPointF actual = projected(QVector3D(static_cast<float>(world.x),
                                                   static_cast<float>(world.y),
                                                   static_cast<float>(world.z)));
        const QPointF expected =
            independentProject(view.size(), dpr, orientation, log2Zoom, world);
        if ((actual - expected).manhattanLength() > 1e-3)
            return false;
    }
    const QVector3D nearDepth = scene->projection.map(QVector3D(1.0f, 1.0f, -2.0f));
    const QVector3D farDepth = scene->projection.map(QVector3D(1.0f, 1.0f, -15.0f));
    return std::abs(nearDepth.x() - farDepth.x()) < 1e-5f &&
           std::abs(nearDepth.y() - farDepth.y()) < 1e-5f;
}

bool chosenColorPixel(const QColor &pixel)
{
    return pixel.green() > pixel.red() + 4 && pixel.blue() > pixel.red() + 4;
}

bool pairedColorPixel(const QColor &pixel)
{
    return pixel.red() > pixel.green() + 4 && pixel.red() > pixel.blue() + 4;
}

void sessionInputRoutingImpl()
{
    // A non-default attached session detaches back to default view state, closes
    // popups and leaves writes/Qt input ignored.
    {
        SpaceView detached;
        detached.resize(320, 240);
        detached.show();
        QVERIFY(QTest::qWaitForWindowExposed(&detached));
        auto *sourcePopup = detached.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = detached.findChild<QWidget *>("resolution-popup");
        QVERIFY(sourcePopup && resolutionPopup);
        const char *attachedConfig =
            "resolution = 5\n"
            "preview_count = 3\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = true\n";
        auto opened = openSession(attachedConfig);
        QVERIFY(opened);
        QCOMPARE(opened->dispatch(SessionInput::setAv(1.25), std::chrono::nanoseconds{0}).outcome,
                 SessionOutcome::Applied);
        QCOMPARE(opened->dispatch(SessionInput::toggle(), std::chrono::nanoseconds{0}).outcome,
                 SessionOutcome::Applied);
        {
            AttachedSession attached(detached, std::move(*opened),
                                     [&detached](const auto &frame, const auto &effects) {
                                         detached.presentSessionView(frame, effects);
                                     });
            QCOMPARE(detached.av(), 1.25);
            QCOMPARE(detached.resolution(), 5);
            QVERIFY(detached.alternatingEnabled());
            QVERIFY(detached.complementaryDisplayEnabled());
            QCOMPARE(detached.phase(), RunPhase::Running);
            QVERIFY(detached.previewCircles().isEmpty());
            QTest::mouseClick(&detached, Qt::LeftButton, {}, {160, 120});
            QVERIFY(sourcePopup->isVisible());
            QTest::mouseClick(&detached, Qt::RightButton, {}, {300, 220});
            QVERIFY(resolutionPopup->isVisible());
            QVERIFY(sourcePopup->isVisible());
        }
        QVERIFY(!sourcePopup->isVisible());
        QVERIFY(!resolutionPopup->isVisible());
        QCOMPARE(detached.av(), 0.0);
        QCOMPARE(detached.resolution(), 1);
        QCOMPARE(detached.simulationFrame(), qint64(0));
        QCOMPARE(detached.phase(), RunPhase::Stopped);
        QVERIFY(!detached.alternatingEnabled());
        QVERIFY(!detached.complementaryDisplayEnabled());
        QCOMPARE(detached.previewCircles().size(), 4);
        const auto before = *detached.frame();
        QTest::mousePress(&detached, Qt::RightButton, {}, {300, 200});
        QTest::mouseRelease(&detached, Qt::RightButton, {}, {300, 200});
        QVERIFY(!resolutionPopup->isVisible());
        QVERIFY(!sourcePopup->isVisible());
        detached.setAv(2.0);
        detached.setResolution(5);
        QCOMPARE(detached.av(), 0.0);
        QCOMPARE(detached.resolution(), 1);
        QVERIFY(!sendWheel(detached, {0, 120}));
        QTest::mousePress(&detached, Qt::LeftButton, {}, {20, 20});
        QTest::mouseMove(&detached, {100, 60});
        QTest::mouseRelease(&detached, Qt::LeftButton, {}, {100, 60});
        QTest::mouseClick(&detached, Qt::LeftButton, {}, {160, 120});
        QTest::mouseClick(&detached, Qt::RightButton, {}, {300, 220});
        QCOMPARE(detached.frame()->worldToView, before.worldToView);
        QCOMPARE(detached.frame()->projection, before.projection);
        QCOMPARE(detached.av(), 0.0);
        QCOMPARE(detached.resolution(), 1);
        QCOMPARE(detached.simulationFrame(), qint64(0));
        QCOMPARE(detached.phase(), RunPhase::Stopped);
        QCOMPARE(detached.previewCircles().size(), 4);
        QVERIFY(!sourcePopup->isVisible());
        QVERIFY(!resolutionPopup->isVisible());
    }

    // Source click/drag, wheel variants and degenerate input through the session.
    {
        SpaceView view;
        view.resize(600, 480);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto clock = EmissionClock::open(view, dropConfig);
        QVERIFY(clock);
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        QVERIFY(sourcePopup && resolutionPopup);
        QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
        QVERIFY(view.frame());
        QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));

        const QPoint source(view.width() / 2, view.height() / 2);
        const auto initial = *view.frame();

        QVERIFY(!sendWheel(view, {0, 0}));
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.frame()->projection, initial.projection);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);

        QVERIFY(!sendWheel(view, {120, 0}));
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.frame()->projection, initial.projection);

        QVERIFY(sendWheel(view, {}, {0, -10}));
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QVERIFY(view.frame()->projection != initial.projection);
        const auto afterPixelWheel = *view.frame();
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);

        QVERIFY(sendWheel(view, {0, 120}));
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QVERIFY(view.frame()->projection != afterPixelWheel.projection);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);

        // Below-threshold source press/move/release opens the popup once.
        QTest::mousePress(&view, Qt::LeftButton, {}, source);
        QTest::mouseMove(&view, source + QPoint(QApplication::startDragDistance() - 1, 0));
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        const QPoint sourceOpened = sourcePopup->pos();
        QCOMPARE(sourceOpened,
                 QPoint(source.x() - sourcePopup->width() / 2,
                        source.y() - 24 - sourcePopup->height()));
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QTest::keyClick(sourcePopup, Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());

        // Crossing the drag threshold orbits and suppresses the popup.
        const QPoint crossing(source.x() + QApplication::startDragDistance() + 1, source.y());
        QTest::mousePress(&view, Qt::LeftButton, {}, source);
        QTest::mouseMove(&view, crossing);
        QVERIFY(view.frame()->worldToView != initial.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, crossing);
        QVERIFY(!sourcePopup->isVisible());
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);

        // Non-finite pointer input leaves an active gesture and the image untouched.
        QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
        const auto beforeInvalid = *view.frame();
        const QImage imageBeforeInvalid = view.grab().toImage();
        QMouseEvent nanMove(QEvent::MouseMove,
                            QPointF(std::numeric_limits<double>::quiet_NaN(),
                                    std::numeric_limits<double>::quiet_NaN()),
                            QPointF(view.mapToGlobal(view.rect().center())),
                            Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &nanMove);
        QCOMPARE(view.frame()->worldToView, beforeInvalid.worldToView);
        QCOMPARE(view.frame()->projection, beforeInvalid.projection);
        QCOMPARE(view.grab().toImage(), imageBeforeInvalid);
        // The active gesture survives the rejected move and still orbits.
        QTest::mouseMove(&view, {120, 80});
        QVERIFY(view.frame()->worldToView != beforeInvalid.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {120, 80});

        // Non-finite and out-of-range presses/releases are rejected without
        // opening popups or changing the camera/image.
        const auto stableFrame = *view.frame();
        const QImage stableImage = view.grab().toImage();
        const auto sendPointer = [&](QEvent::Type type, const QPointF &position,
                                     Qt::MouseButton button, Qt::MouseButtons buttons) {
            QMouseEvent event(type, position, QPointF(view.mapToGlobal(QPoint(0, 0))),
                              button, buttons, Qt::NoModifier);
            QApplication::sendEvent(&view, &event);
            return event.isAccepted();
        };
        const QPointF nanPosition(std::numeric_limits<double>::quiet_NaN(),
                                  std::numeric_limits<double>::quiet_NaN());
        const QPointF hugePosition(1e300, 1e300);
        QVERIFY(!sendPointer(QEvent::MouseButtonPress, nanPosition, Qt::LeftButton,
                             Qt::LeftButton));
        QVERIFY(!sendPointer(QEvent::MouseButtonPress, hugePosition, Qt::LeftButton,
                             Qt::LeftButton));
        QVERIFY(!sendPointer(QEvent::MouseButtonPress, nanPosition, Qt::RightButton,
                             Qt::RightButton));
        QVERIFY(!sendPointer(QEvent::MouseButtonPress, hugePosition, Qt::RightButton,
                             Qt::RightButton));
        QVERIFY(!sourcePopup->isVisible());
        QVERIFY(!resolutionPopup->isVisible());
        QCOMPARE(view.frame()->worldToView, stableFrame.worldToView);
        QCOMPARE(view.frame()->projection, stableFrame.projection);
        QCOMPARE(view.grab().toImage(), stableImage);

        // An invalid release cancels the active gesture instead of leaving it stuck.
        QTest::mousePress(&view, Qt::LeftButton, {}, {30, 30});
        const auto beforeInvalidRelease = *view.frame();
        QVERIFY(!sendPointer(QEvent::MouseButtonRelease, nanPosition, Qt::LeftButton,
                             Qt::NoButton));
        QMouseEvent heldMove(QEvent::MouseMove, QPointF(150, 100),
                             QPointF(view.mapToGlobal(QPoint(150, 100))),
                             Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &heldMove);
        QCOMPARE(view.frame()->worldToView, beforeInvalidRelease.worldToView);
        QVERIFY(!resolutionPopup->isVisible());

        // Middle-button events are not swallowed by the session pointer route.
        QMouseEvent middlePress(QEvent::MouseButtonPress, QPointF(40, 40),
                                QPointF(view.mapToGlobal(QPoint(40, 40))),
                                Qt::MiddleButton, Qt::MiddleButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &middlePress);
        QVERIFY(!middlePress.isAccepted());
        QMouseEvent middleRelease(QEvent::MouseButtonRelease, QPointF(40, 40),
                                  QPointF(view.mapToGlobal(QPoint(40, 40))),
                                  Qt::MiddleButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &middleRelease);
        QVERIFY(!middleRelease.isAccepted());

        // Losing the mouse grab cancels an active gesture instead of leaving it stuck.
        QTest::mousePress(&view, Qt::LeftButton, {}, {30, 30});
        const auto beforeCancel = *view.frame();
        QEvent ungrab(QEvent::UngrabMouse);
        QApplication::sendEvent(&view, &ungrab);
        QMouseEvent postCancelMove(QEvent::MouseMove, QPointF(150, 100),
                                   QPointF(view.mapToGlobal(QPoint(150, 100))),
                                   Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &postCancelMove);
        QCOMPARE(view.frame()->worldToView, beforeCancel.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {150, 100});
    }

    // Right-click anchor placement, overlay consumption and hit targets.
    {
        SpaceView view;
        view.resize(700, 520);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto clock = EmissionClock::open(view, dropConfig);
        QVERIFY(clock);
        RunControls controls(view, *clock);
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        QVERIFY(sourcePopup && resolutionPopup);
        auto *play = controls.findChild<QToolButton *>("play");
        QVERIFY(play);

        const auto initial = *view.frame();
        const QPoint source(view.width() / 2, view.height() / 2);

        // Session-backed right-click placement: above, below and clamped at edges.
        QTest::mouseClick(&view, Qt::RightButton, {}, {550, 300});
        QVERIFY(resolutionPopup->isVisible());
        QVERIFY(!sourcePopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), QPoint(550 - 122, 300 - 12 - 136));
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);
        QVERIFY(!resolutionPopup->isVisible());

        QTest::mouseClick(&view, Qt::RightButton, {}, {400, 40});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), QPoint(400 - 122, 40 + 12));
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);

        QTest::mouseClick(&view, Qt::RightButton, {}, {690, 200});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), QPoint(700 - 244 - 8, 200 - 12 - 136));
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(resolutionPopup->geometry()));
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);

        // Right-click on controls or an open popup never opens resolution.
        QTest::mouseClick(play, Qt::RightButton);
        QVERIFY(!resolutionPopup->isVisible());
        QTest::mouseClick(&view, Qt::RightButton, {}, controls.geometry().center());
        QVERIFY(!resolutionPopup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        const QPoint sourceOpened = sourcePopup->pos();
        QTest::mouseClick(&view, Qt::RightButton, {}, sourcePopup->geometry().center());
        QVERIFY(!resolutionPopup->isVisible());
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QTest::mouseClick(&view, Qt::RightButton, {}, controls.geometry().center());
        QVERIFY(!resolutionPopup->isVisible());
        QTest::keyClick(sourcePopup, Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());

        // Left press/move/release in the controls overlay reaches SpaceView but
        // does not orbit.
        const auto beforeControls = *view.frame();
        const QPoint controlsPoint = controls.geometry().center();
        QTest::mousePress(&view, Qt::LeftButton, {}, controlsPoint);
        QTest::mouseMove(&view, controlsPoint + QPoint(80, 30));
        QTest::mouseRelease(&view, Qt::LeftButton, {}, controlsPoint + QPoint(80, 30));
        QCOMPARE(view.frame()->worldToView, beforeControls.worldToView);

        // Right-click resolution request and repeated fixed-position requests.
        QTest::mouseClick(&view, Qt::RightButton, {}, {40, 40});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        const QPoint resolutionOpened = resolutionPopup->pos();
        QTest::mouseClick(&view, Qt::RightButton, {}, {420, 460});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);

        // Right-click on the source hit target also requests resolution.
        QTest::mouseClick(&view, Qt::RightButton, {}, source);
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.simulationFrame(), qint64(0));
        const QPoint sourceResolutionOpened = resolutionPopup->pos();

        // Right-click on popup surfaces and control bar is ignored.
        QTest::mouseClick(resolutionPopup, Qt::RightButton, {}, {80, 50});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), sourceResolutionOpened);
        QCOMPARE(view.resolution(), 2);
        auto *segment5 = resolutionPopup->findChild<QAbstractButton *>("resolution-5");
        QVERIFY(segment5);
        QTest::mouseClick(segment5, Qt::RightButton);
        QVERIFY(!segment5->isChecked());
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), sourceResolutionOpened);
        QTest::mouseClick(play, Qt::RightButton);
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.phase(), RunPhase::Stopped);

        // Source popup stays open and fixed while resolution opens and is used.
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        const QPoint sourceOpenedAgain = sourcePopup->pos();
        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 420});
        QVERIFY(sourcePopup->isVisible());
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpenedAgain);
        QTest::mouseClick(segment5, Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpenedAgain);
        QVERIFY(resolutionPopup->isVisible());

        // Left press on overlay surfaces is consumed and does not orbit.
        const auto beforeOverlay = *view.frame();
        QTest::mousePress(resolutionPopup, Qt::LeftButton, {}, {20, 120});
        QTest::mouseMove(resolutionPopup, {120, 120});
        QTest::mouseRelease(resolutionPopup, Qt::LeftButton, {}, {120, 120});
        QCOMPARE(view.frame()->worldToView, beforeOverlay.worldToView);
        QTest::mouseClick(&view, Qt::LeftButton, {}, resolutionPopup->geometry().center());
        QCOMPARE(view.frame()->worldToView, beforeOverlay.worldToView);

        // Clicking the source target keeps both popups open; source raises.
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpenedAgain);

        // Outside click closes both and still starts an orbit drag.
        QTest::mousePress(&view, Qt::LeftButton, {}, {view.width() - 20, 20});
        QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
        QTest::mouseMove(&view, {600, 90});
        QVERIFY(view.frame()->worldToView != beforeOverlay.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {600, 90});

        // An active left drag continues orbiting while crossing the controls overlay.
        const auto beforeCrossing = *view.frame();
        QTest::mousePress(&view, Qt::LeftButton, {}, {80, 80});
        QTest::mouseMove(&view, controlsPoint);
        QVERIFY(view.frame()->worldToView != beforeCrossing.worldToView);
        const auto afterOverlayCrossing = *view.frame();
        QTest::mouseMove(&view, {200, 160});
        QVERIFY(view.frame()->worldToView != afterOverlayCrossing.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {200, 160});
        QVERIFY(!sourcePopup->isVisible());
    }

    // Programmatic session right-press fallback and stale-anchor protection.
    {
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        SpaceView view;
        view.resize(700, 520);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        QVERIFY(sourcePopup && resolutionPopup);

        const QPoint source = view.rect().center();
        QTest::mouseClick(&view, Qt::RightButton, {}, source);
        QVERIFY(resolutionPopup->isVisible());
        const QPoint centerPlacement = resolutionPopup->pos();
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);
        QVERIFY(!resolutionPopup->isVisible());

        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        QTest::mouseClick(&view, Qt::RightButton, {}, sourcePopup->geometry().center());
        QVERIFY(!resolutionPopup->isVisible());
        QTest::keyClick(sourcePopup, Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());

        chaos::interaction::PointerInput rightPress;
        rightPress.action = chaos::interaction::PointerAction::Press;
        rightPress.changedButton = chaos::interaction::PointerButton::Right;
        rightPress.heldMask = chaos::interaction::PointerButton::Right;
        rightPress.x = 10.0;
        rightPress.y = 10.0;
        rightPress.target = chaos::interaction::HitTarget::Scene;
        attached.driver().dispatch(SessionInput::pointerInput(rightPress));
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), centerPlacement);
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(resolutionPopup->geometry()));
    }

    // Session-backed source popup placement flips below near the top edge.
    {
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        QVERIFY(setStoppedAv(*opened, 7.25));
        QVERIFY(runDropTo(*opened, 2.0, true));
        SpaceView view;
        view.resize(700, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        QVERIFY(sourcePopup);
        QVERIFY(sendWheel(view, {0, -1920}));
        QTest::mousePress(&view, Qt::LeftButton, {}, {100, 100});
        QTest::mouseMove(&view, {200, 200});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {200, 200});
        const auto frameView = attached.driver().view();
        const QPointF projected =
            independentProject(view.size(), view.devicePixelRatioF(), frameView.orientation,
                               frameView.log2Zoom, {frameView.snapshot.sourceX, 0.0, 0.0});
        QVERIFY(view.rect().adjusted(16, 16, -16, -16).contains(projected.toPoint()));
        QTest::mouseClick(&view, Qt::LeftButton, {}, projected.toPoint());
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(),
                 QPoint(qRound(projected.x()) - sourcePopup->width() / 2,
                        qRound(projected.y()) + 24));
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(sourcePopup->geometry()));
    }

    // Hit target follows the session FrameView projection after a camera change.
    {
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        QVERIFY(setStoppedAv(*opened, 7.25));
        QVERIFY(runDropTo(*opened, 2.0, true));
        QCOMPARE(opened->view().snapshot.frame, qint64(120));
        QCOMPARE(opened->view().snapshot.phase, RunPhase::Paused);

        SpaceView view;
        view.resize(700, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        QVERIFY(sourcePopup);

        auto beforeOrbit = attached.driver().view();
        const QPointF projected =
            independentProject(view.size(), view.devicePixelRatioF(),
                               beforeOrbit.orientation, beforeOrbit.log2Zoom,
                               {beforeOrbit.snapshot.sourceX, 0.0, 0.0});
        QTest::mouseClick(&view, Qt::LeftButton, {}, projected.toPoint());
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(view.jelenpontColor(), approvedTurquoise);
        QTest::keyClick(sourcePopup, Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());

        const QPoint oldPoint = projected.toPoint();
        QTest::mousePress(&view, Qt::LeftButton, {}, {40, 40});
        QTest::mouseMove(&view, {220, 130});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {220, 130});
        const auto afterView = attached.driver().view();
        QVERIFY(afterView.orientation.x != beforeOrbit.orientation.x ||
                afterView.orientation.y != beforeOrbit.orientation.y ||
                afterView.orientation.z != beforeOrbit.orientation.z);
        QVERIFY(checkOrthographicFrame(view, afterView.orientation, afterView.log2Zoom));
        QCOMPARE(afterView.snapshot.frame, qint64(120));
        QCOMPARE(afterView.snapshot.phase, RunPhase::Paused);

        const QPointF movedPoint =
            independentProject(view.size(), view.devicePixelRatioF(),
                               afterView.orientation, afterView.log2Zoom,
                               {afterView.snapshot.sourceX, 0.0, 0.0});
        QVERIFY((movedPoint - projected).manhattanLength() > 2.0);
        QTest::mouseClick(&view, Qt::LeftButton, {}, oldPoint);
        QVERIFY(!sourcePopup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, movedPoint.toPoint());
        QVERIFY(sourcePopup->isVisible());
    }
}

void sessionCameraPhasesImpl()
{
    struct PhaseCase
    {
        const char *name;
        double seconds;
        bool pause;
        RunPhase phase;
        qint64 frame;
    };
    const PhaseCase cases[]{
        {"stopped", 0.0, false, RunPhase::Stopped, 0},
        {"running", 0.0, false, RunPhase::Running, 0},
        {"paused", 2.0, true, RunPhase::Paused, 120},
        {"held", 10.0, false, RunPhase::Held, 600},
    };

    for (const PhaseCase &phaseCase : cases) {
        const bool runningCase = phaseCase.phase == RunPhase::Running;
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        if (runningCase) {
            QCOMPARE(opened->view().snapshot.phase, RunPhase::Stopped);
        } else if (phaseCase.phase != RunPhase::Stopped) {
            QVERIFY(runDropTo(*opened, phaseCase.seconds, phaseCase.pause));
            QCOMPARE(opened->view().snapshot.phase, phaseCase.phase);
            QCOMPARE(opened->view().snapshot.frame, phaseCase.frame);
        } else {
            QCOMPARE(opened->view().snapshot.frame, qint64(0));
        }

        SpaceView view;
        view.resize(520, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        auto *timer = attached.driver().findChild<QChronoTimer *>();
        QVERIFY(timer);
        if (runningCase) {
            // Start through the production driver edge so the wake token and
            // timer are live while camera input is applied.
            attached.driver().toggle();
            timer->setInterval(std::chrono::minutes(1));
            QCOMPARE(attached.driver().view().snapshot.phase, RunPhase::Running);
            QCOMPARE(attached.driver().view().snapshot.frame, qint64(0));
            QVERIFY(attached.driver().pendingWakeToken().has_value());
            QVERIFY(timer->isActive());
        } else {
            QCOMPARE(attached.driver().view().snapshot.phase, phaseCase.phase);
            QCOMPARE(attached.driver().view().snapshot.frame, phaseCase.frame);
        }

        const auto before = attached.driver().view();
        const auto beforeWake = attached.driver().pendingWakeToken();
        const auto beforeFrame = *view.frame();
        const auto beforeRevision = before.snapshot.revision;
        if (runningCase)
            QVERIFY(beforeWake.has_value());

        // Orbit and zoom work in every phase without touching simulation state.
        QSignalSpy paintSpy(&view, &SpaceView::framePainted);
        QVERIFY(paintSpy.isValid());
        QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
        QTest::mouseMove(&view, {140, 90});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {140, 90});
        QCoreApplication::processEvents();
        QVERIFY(paintSpy.count() > 0);
        const auto afterOrbit = attached.driver().view();
        QVERIFY(afterOrbit.orientation.x != before.orientation.x ||
                afterOrbit.orientation.y != before.orientation.y ||
                afterOrbit.orientation.z != before.orientation.z);
        QVERIFY(view.frame()->worldToView != beforeFrame.worldToView);
        QVERIFY(checkOrthographicFrame(view, afterOrbit.orientation, afterOrbit.log2Zoom));
        QCOMPARE(afterOrbit.snapshot.phase, phaseCase.phase);
        QCOMPARE(afterOrbit.snapshot.frame, phaseCase.frame);
        QCOMPARE(afterOrbit.snapshot.revision, beforeRevision);
        QCOMPARE(view.simulationFrame(), phaseCase.frame);
        QCOMPARE(view.phase(), phaseCase.phase);
        QCOMPARE(attached.driver().pendingWakeToken(), beforeWake);
        QCOMPARE(timer->isActive(), runningCase);

        const auto beforeWheel = *view.frame();
        const int paintsBeforeWheel = paintSpy.count();
        QVERIFY(sendWheel(view, {0, 120}));
        QCoreApplication::processEvents();
        QVERIFY(paintSpy.count() > paintsBeforeWheel);
        const auto afterWheel = attached.driver().view();
        QVERIFY(std::abs(afterWheel.log2Zoom - (afterOrbit.log2Zoom + 120.0 / 960.0)) < 1e-12);
        QVERIFY(view.frame()->projection != beforeWheel.projection);
        QCOMPARE(view.frame()->worldToView, beforeWheel.worldToView);
        QCOMPARE(afterWheel.snapshot.revision, beforeRevision);
        QCOMPARE(afterWheel.snapshot.frame, phaseCase.frame);
        QCOMPARE(afterWheel.snapshot.phase, phaseCase.phase);
        QCOMPARE(attached.driver().pendingWakeToken(), beforeWake);
        QCOMPARE(timer->isActive(), runningCase);
        QVERIFY(!attached.driver().pendingPaintToken().has_value());
        QVERIFY(checkOrthographicFrame(view, afterWheel.orientation, afterWheel.log2Zoom));

        // Angle delta takes precedence over pixel delta and zoom changes exactly.
        const int paintsBeforePrecedence = paintSpy.count();
        QVERIFY(sendWheel(view, {0, 120}, {0, -65}));
        QCoreApplication::processEvents();
        QVERIFY(paintSpy.count() > paintsBeforePrecedence);
        const auto afterPrecedenceWheel = attached.driver().view();
        QVERIFY(std::abs(afterPrecedenceWheel.log2Zoom -
                         (afterWheel.log2Zoom + 120.0 / 960.0)) < 1e-12);
        QCOMPARE(afterPrecedenceWheel.snapshot.revision, beforeRevision);
        QCOMPARE(afterPrecedenceWheel.snapshot.frame, phaseCase.frame);
        QCOMPARE(afterPrecedenceWheel.snapshot.phase, phaseCase.phase);
        QVERIFY(checkOrthographicFrame(view, afterPrecedenceWheel.orientation,
                                       afterPrecedenceWheel.log2Zoom));

        if (phaseCase.phase == RunPhase::Stopped || phaseCase.phase == RunPhase::Held) {
            const auto cameraOrientation = attached.driver().view().orientation;
            const double zoom = attached.driver().view().log2Zoom;
            attached.driver().stop();
            QCOMPARE(view.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(attached.driver().view().orientation.x, cameraOrientation.x);
            QCOMPARE(attached.driver().view().orientation.y, cameraOrientation.y);
            QCOMPARE(attached.driver().view().orientation.z, cameraOrientation.z);
            QCOMPARE(attached.driver().view().orientation.w, cameraOrientation.w);
            QCOMPARE(attached.driver().view().log2Zoom, zoom);
            attached.driver().toggle();
            QCOMPARE(attached.driver().view().snapshot.phase, RunPhase::Running);
            QCOMPARE(attached.driver().view().orientation.x, cameraOrientation.x);
            QCOMPARE(attached.driver().view().orientation.y, cameraOrientation.y);
            QCOMPARE(attached.driver().view().orientation.z, cameraOrientation.z);
            QCOMPARE(attached.driver().view().orientation.w, cameraOrientation.w);
            QCOMPARE(attached.driver().view().log2Zoom, zoom);
            attached.driver().stop();
        }
    }

    // Slowdown camera input echoes the pending paint token without arming the timer.
    {
        constexpr const char *slowdown =
            "frame_handling = \"slowdown\"\n"
            "resolution = 2\n"
            "preview_count = 4\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = false\n";
        auto opened = openSession(slowdown);
        QVERIFY(opened);
        SpaceView view;
        view.resize(520, 400);
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        auto *timer = attached.driver().findChild<QChronoTimer *>();
        QVERIFY(timer);
        attached.driver().toggle();
        QCOMPARE(attached.driver().view().snapshot.phase, RunPhase::Running);
        QCOMPARE(attached.driver().view().snapshot.frame, qint64(0));
        QVERIFY(!attached.driver().pendingWakeToken().has_value());
        const auto pendingPaint = attached.driver().pendingPaintToken();
        QVERIFY(pendingPaint.has_value());
        QVERIFY(!timer->isActive());
        const auto before = attached.driver().view();

        QMouseEvent press(QEvent::MouseButtonPress, QPointF(20, 20), QPointF(20, 20),
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &press);
        QMouseEvent move(QEvent::MouseMove, QPointF(140, 90), QPointF(140, 90),
                         Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &move);
        QMouseEvent release(QEvent::MouseButtonRelease, QPointF(140, 90), QPointF(140, 90),
                            Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &release);
        QCOMPARE(attached.driver().pendingPaintToken(), pendingPaint);
        QVERIFY(!attached.driver().pendingWakeToken().has_value());
        QVERIFY(!timer->isActive());
        const auto afterOrbit = attached.driver().view();
        QVERIFY(afterOrbit.orientation.x != before.orientation.x ||
                afterOrbit.orientation.y != before.orientation.y ||
                afterOrbit.orientation.z != before.orientation.z);
        QVERIFY(checkOrthographicFrame(view, afterOrbit.orientation, afterOrbit.log2Zoom));
        QCOMPARE(afterOrbit.snapshot.revision, before.snapshot.revision);
        QCOMPARE(afterOrbit.snapshot.frame, before.snapshot.frame);
        QCOMPARE(afterOrbit.snapshot.phase, before.snapshot.phase);

        QVERIFY(sendWheel(view, {0, 120}));
        QCOMPARE(attached.driver().pendingPaintToken(), pendingPaint);
        QVERIFY(!attached.driver().pendingWakeToken().has_value());
        QVERIFY(!timer->isActive());
        const auto afterWheel = attached.driver().view();
        QCOMPARE(afterWheel.snapshot.revision, before.snapshot.revision);
        QCOMPARE(afterWheel.snapshot.frame, before.snapshot.frame);
        QCOMPARE(afterWheel.snapshot.phase, before.snapshot.phase);

        attached.driver().painted();
        QVERIFY(!attached.driver().pendingPaintToken().has_value());
        QVERIFY(attached.driver().pendingWakeToken().has_value());
        QVERIFY(timer->isActive());
        timer->setInterval(std::chrono::minutes(1));
        attached.driver().stop();
    }
}

void sessionCommandPathImpl()
{
    auto opened = openSession(dropConfig);
    QVERIFY(opened);
    SpaceView view;
    view.resize(600, 480);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    struct PresentRecord
    {
        bool repaint = false;
        bool phaseChanged = false;
        bool runStarted = false;
        bool sourcePopup = false;
        bool resolutionPopup = false;
        std::uint64_t revision = 0;
        RunPhase phase = RunPhase::Stopped;
        qint64 frame = 0;
        double av = 0.0;
        int resolution = 0;
    };
    std::vector<PresentRecord> records;
    AttachedSession attached(view, std::move(*opened),
                             [&](const auto &frame, const auto &effects) {
                                 PresentRecord record;
                                 record.repaint = effects.requestRepaint;
                                 record.phaseChanged = effects.phaseChanged;
                                 record.runStarted = effects.runStarted;
                                 record.sourcePopup = effects.sourcePopupRequested;
                                 record.resolutionPopup = effects.resolutionPopupRequested;
                                 record.revision = frame.snapshot.revision;
                                 record.phase = frame.snapshot.phase;
                                 record.frame = frame.snapshot.frame;
                                 record.av = frame.snapshot.av;
                                 record.resolution = frame.snapshot.resolution;
                                 records.push_back(record);
                                 view.presentSessionView(frame, effects);
                             });
    QCOMPARE(view.previewCircles().size(), 4);

    // AV edits from the popup controls go through the session and present a repaint.
    const QPoint source(view.width() / 2, view.height() / 2);
    QTest::mouseClick(&view, Qt::LeftButton, {}, source);
    auto *sourcePopup = view.findChild<QWidget *>("source-popup");
    auto *field = view.findChild<QLineEdit *>("av-field");
    auto *slider = view.findChild<QSlider *>("av-slider");
    QVERIFY(sourcePopup && field && slider && sourcePopup->isVisible());
    QVERIFY(!records.empty());
    QVERIFY(records.back().sourcePopup);
    QVERIFY(!records.back().repaint);
    const auto afterOpenRevision = attached.driver().view().snapshot.revision;
    const int recordsAfterOpen = int(records.size());

    field->setText("1.5");
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(attached.driver().view().snapshot.av, 1.5);
    QCOMPARE(view.av(), 1.5);
    QVERIFY(attached.driver().view().snapshot.revision > afterOpenRevision);
    QCOMPARE(records.back().av, 1.5);
    QVERIFY(records.back().repaint);
    QCOMPARE(int(records.size()), recordsAfterOpen + 1);

    slider->setValue(10);
    QCOMPARE(attached.driver().view().snapshot.av, 0.5);
    QCOMPARE(view.av(), 0.5);
    QVERIFY(attached.driver().view().snapshot.revision > afterOpenRevision);
    QVERIFY(records.back().repaint);

    // Rejected AV edits leave the session, presentation records and field unchanged.
    const auto beforeInvalidText = attached.driver().view().snapshot;
    const int recordsBeforeInvalidText = int(records.size());
    field->setText("not-a-number");
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(attached.driver().view().snapshot.revision, beforeInvalidText.revision);
    QCOMPARE(attached.driver().view().snapshot.av, beforeInvalidText.av);
    QCOMPARE(view.av(), beforeInvalidText.av);
    QCOMPARE(int(records.size()), recordsBeforeInvalidText);
    QVERIFY(field->property("invalid").toBool());
    QCOMPARE(field->text(), QStringLiteral("0.5"));

    const int recordsBeforeInvalidAv = int(records.size());
    view.setAv(std::numeric_limits<double>::quiet_NaN());
    view.setAv(-1.0);
    QCOMPARE(attached.driver().view().snapshot.revision, beforeInvalidText.revision);
    QCOMPARE(attached.driver().view().snapshot.av, beforeInvalidText.av);
    QCOMPARE(view.av(), beforeInvalidText.av);
    QCOMPARE(int(records.size()), recordsBeforeInvalidAv);

    // Resolution selection from the right-click popup goes through the session.
    const auto beforeResolutionRevision = attached.driver().view().snapshot.revision;
    QTest::mouseClick(&view, Qt::RightButton, {}, {620, 80});
    auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
    QVERIFY(resolutionPopup && resolutionPopup->isVisible());
    QVERIFY(records.back().resolutionPopup);
    QVERIFY(!records.back().repaint);
    auto *segment5 = resolutionPopup->findChild<QAbstractButton *>("resolution-5");
    QVERIFY(segment5);
    const int beforeSelection = int(records.size());
    QTest::mouseClick(segment5, Qt::LeftButton);
    QCOMPARE(attached.driver().view().snapshot.resolution, 5);
    QCOMPARE(view.resolution(), 5);
    QVERIFY(attached.driver().view().snapshot.revision > beforeResolutionRevision);
    QVERIFY(records.back().repaint);
    QCOMPARE(int(records.size()), beforeSelection + 1);

    // Rejected programmatic resolution fallback leaves state, records and popup controls unchanged.
    auto *resolutionCurrent = view.findChild<QLabel *>("resolution-current");
    QVERIFY(resolutionCurrent);
    const auto beforeProgrammaticResolution = attached.driver().view().snapshot;
    const int recordsBeforeProgrammaticResolution = int(records.size());
    view.setResolution(1);
    QCOMPARE(view.resolution(), beforeProgrammaticResolution.resolution);
    QCOMPARE(attached.driver().view().snapshot.resolution,
             beforeProgrammaticResolution.resolution);
    QCOMPARE(attached.driver().view().snapshot.revision,
             beforeProgrammaticResolution.revision);
    QCOMPARE(int(records.size()), recordsBeforeProgrammaticResolution);
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("5"));
    QVERIFY(segment5->isChecked());

    // Toggle/Stop command path effects are emitted through the same session edge.
    const auto beforeStart = attached.driver().view().snapshot;
    attached.driver().toggle();
    QCOMPARE(view.phase(), RunPhase::Running);
    QCOMPARE(view.simulationFrame(), qint64(0));
    QVERIFY(records.back().runStarted);
    QVERIFY(records.back().phaseChanged);
    QVERIFY(records.back().repaint);
    QVERIFY(records.back().revision > beforeStart.revision);
    attached.driver().toggle();
    QCOMPARE(view.phase(), RunPhase::Paused);
    QVERIFY(records.back().phaseChanged);
    QCOMPARE(attached.driver().view().snapshot.frame, qint64(0));
    attached.driver().stop();
    QCOMPARE(view.phase(), RunPhase::Stopped);
    QCOMPARE(view.simulationFrame(), qint64(0));
    QCOMPARE(view.resolution(), 5);
    QCOMPARE(view.av(), 0.5);

    // Desktop run controls and popup edits drive the production EmissionClock path.
    SpaceView controlView;
    controlView.resize(700, 520);
    auto clock = EmissionClock::open(controlView, dropConfig);
    QVERIFY(clock);
    RunControls controls(controlView, *clock);
    controlView.show();
    QVERIFY(QTest::qWaitForWindowExposed(&controlView));
    auto *play = controls.findChild<QToolButton *>("play");
    auto *stop = controls.findChild<QToolButton *>("stop");
    QVERIFY(play && stop);
    QTest::mouseClick(play, Qt::LeftButton);
    QCOMPARE(clock->phase(), RunPhase::Running);
    QCOMPARE(controlView.phase(), RunPhase::Running);
    QTest::mouseClick(play, Qt::LeftButton);
    QCOMPARE(clock->phase(), RunPhase::Paused);
    QCOMPARE(controlView.phase(), RunPhase::Paused);
    QTest::mouseClick(stop, Qt::LeftButton);
    QCOMPARE(clock->phase(), RunPhase::Stopped);
    QCOMPARE(controlView.phase(), RunPhase::Stopped);
    QCOMPARE(controlView.simulationFrame(), qint64(0));

    const QPoint controlSource(controlView.width() / 2, controlView.height() / 2);
    QTest::mouseClick(&controlView, Qt::LeftButton, {}, controlSource);
    auto *controlField = controlView.findChild<QLineEdit *>("av-field");
    QVERIFY(controlField && controlField->isVisible());
    QSignalSpy paintSpy(&controlView, &SpaceView::framePainted);
    QVERIFY(paintSpy.isValid());
    QCoreApplication::processEvents();
    paintSpy.clear();
    controlField->setText("2.25");
    QTest::keyClick(controlField, Qt::Key_Return);
    QCOMPARE(controlView.av(), 2.25);
    QCoreApplication::processEvents();
    QVERIFY(paintSpy.count() > 0);
    paintSpy.clear();
    QTest::mouseClick(&controlView, Qt::RightButton, {}, {650, 80});
    auto *controlSegment = controlView.findChild<QAbstractButton *>("resolution-5");
    QVERIFY(controlSegment && controlSegment->isVisible());
    paintSpy.clear();
    QTest::mouseClick(controlSegment, Qt::LeftButton);
    QCOMPARE(controlView.resolution(), 5);
    QCOMPARE(controlView.av(), 2.25);
    QCoreApplication::processEvents();
    QVERIFY(paintSpy.count() > 0);
}

void sessionCoherentPresentationImpl()
{
    // Preview circles use the session snapshot, count, AV and camera orientation.
    {
        constexpr const char *bytes =
            "frame_handling = \"drop\"\n"
            "resolution = 2\n"
            "preview_count = 3\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = false\n";
        auto opened = openSession(bytes);
        QVERIFY(opened);
        QVERIFY(setStoppedAv(*opened, 0.5));
        SpaceView view;
        view.resize(400, 300);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        view.setChosenColorIndex(6);
        const QColor chosen(0xFF, 0x6C, 0x05);
        QCOMPARE(view.chosenColor(), chosen);

        const auto initialView = attached.driver().view();
        QVERIFY(checkOrthographicFrame(view, initialView.orientation, initialView.log2Zoom));
        const auto circles = view.previewCircles();
        QCOMPARE(circles.size(), 3);
        const QPointF origin = independentProject(view.size(), view.devicePixelRatioF(),
                                                  initialView.orientation, initialView.log2Zoom,
                                                  {0.0, 0.0, 0.0});
        const Vec3 rotatedX = rotate(initialView.orientation, {1.0, 0.0, 0.0});
        for (int i = 0; i < circles.size(); ++i) {
            const double radius = 30.0 * (i + 1) / 3.0;
            const QPointF expectedCenter =
                origin - QPointF(rotatedX.x, -rotatedX.y) * (0.5 * radius);
            QVERIFY(std::abs(circles[i].radius - radius) < 1e-6);
            QVERIFY((circles[i].center - expectedCenter).manhattanLength() < 1e-6);
        }

        // Ring uses the chosen color at 65% opacity over the background.
        const QPointF ringTop(circles[0].center.x(), circles[0].center.y() - circles[0].radius);
        const QImage stoppedImage = view.grab().toImage();
        const QColor ringBackground(3, 5, 12);
        const double ringAlpha = 166.0 / 255.0;
        const QColor expectedRing(
            qRound(chosen.red() * ringAlpha + ringBackground.red() * (1.0 - ringAlpha)),
            qRound(chosen.green() * ringAlpha + ringBackground.green() * (1.0 - ringAlpha)),
            qRound(chosen.blue() * ringAlpha + ringBackground.blue() * (1.0 - ringAlpha)));
        QColor closestRingPixel;
        int closestDistance = std::numeric_limits<int>::max();
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                const QColor pixel = pixelAt(stoppedImage, ringTop + QPointF(dx, dy));
                const int distance = std::abs(pixel.red() - expectedRing.red()) +
                                     std::abs(pixel.green() - expectedRing.green()) +
                                     std::abs(pixel.blue() - expectedRing.blue());
                if (distance < closestDistance) {
                    closestDistance = distance;
                    closestRingPixel = pixel;
                }
            }
        }
        QVERIFY2(closestDistance <= 12,
                 qPrintable(QStringLiteral("ring actual %1 expected %2")
                                .arg(closestRingPixel.name(), expectedRing.name())));
        QCOMPARE(pixelAt(stoppedImage, circles[0].center), ringBackground);

        // Orbiting the stopped view rotates the preview family axis with the camera.
        QTest::mousePress(&view, Qt::LeftButton, {}, {15, 15});
        QTest::mouseMove(&view, {90, 60});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 60});
        const auto rotatedView = attached.driver().view();
        QVERIFY(checkOrthographicFrame(view, rotatedView.orientation, rotatedView.log2Zoom));
        const Vec3 rotatedAxis = rotate(rotatedView.orientation, {1.0, 0.0, 0.0});
        const QPointF rotatedOrigin =
            independentProject(view.size(), view.devicePixelRatioF(), rotatedView.orientation,
                               rotatedView.log2Zoom, {0.0, 0.0, 0.0});
        const QList<PreviewCircle> rotatedCircles = view.previewCircles();
        QCOMPARE(rotatedCircles.size(), 3);
        for (int i = 0; i < rotatedCircles.size(); ++i) {
            const double radius = 30.0 * (i + 1) / 3.0;
            const QPointF expectedCenter =
                rotatedOrigin - QPointF(rotatedAxis.x, -rotatedAxis.y) * (0.5 * radius);
            QVERIFY((rotatedCircles[i].center - expectedCenter).manhattanLength() < 1e-4);
        }

        // Starting a run hides the preview immediately at frame 0.
        auto *timer = attached.driver().findChild<QChronoTimer *>();
        QVERIFY(timer);
        attached.driver().toggle();
        timer->setInterval(std::chrono::minutes(1));
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QVERIFY(view.previewCircles().isEmpty());
        const QImage runningImage = view.grab().toImage();
        const QPointF probe(circles[0].center.x(), circles[0].center.y() - circles[0].radius);
        QVERIFY(pixelAt(runningImage, probe) == QColor(3, 5, 12));
        attached.driver().stop();
        QVERIFY(!view.previewCircles().isEmpty());

        // Paused at frame 0 hides previews too; Stop restores them.
        attached.driver().toggle();
        timer->setInterval(std::chrono::minutes(1));
        attached.driver().toggle();
        QCOMPARE(view.phase(), RunPhase::Paused);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QVERIFY(view.previewCircles().isEmpty());
        const QImage pausedImage = view.grab().toImage();
        QVERIFY(pixelAt(pausedImage, probe) == QColor(3, 5, 12));
        attached.driver().stop();
        QCOMPARE(view.phase(), RunPhase::Stopped);
        QVERIFY(!view.previewCircles().isEmpty());
    }

    // Session-backed paired source role at an odd impulse and its rendered color.
    {
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        QVERIFY(runDropTo(*opened, 1.0, true));
        QCOMPARE(opened->view().snapshot.frame, qint64(60));
        QCOMPARE(opened->view().snapshot.phase, RunPhase::Paused);
        SpaceView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        const auto frameView = attached.driver().view();
        QCOMPARE(frameView.snapshot.frame, qint64(60));
        QCOMPARE(frameView.roles.source, chaos::interaction::SourceRole::Paired);
        QCOMPARE(view.jelenpontColor(), approvedCoral);
        QVERIFY(view.previewCircles().isEmpty());
        const QPointF source = independentProject(view.size(), view.devicePixelRatioF(),
                                                  frameView.orientation, frameView.log2Zoom,
                                                  {frameView.snapshot.sourceX, 0.0, 0.0});
        QVERIFY(pairedColorPixel(pixelAt(view, source)));
    }

    // Shell roles, palette, hidden interiors, opacity and diffuse lighting at
    // the current DPR for complementary display off and on.
    for (bool complementary : {false, true}) {
        const QByteArray bytes = QByteArray(
            "frame_handling = \"drop\"\n"
            "resolution = 2\n"
            "preview_count = 4\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = ") + (complementary ? "true" : "false") + "\n";
        auto opened = openSession(bytes.constData());
        QVERIFY(opened);
        QVERIFY(setStoppedAv(*opened, 7.25));
        QVERIFY(runDropTo(*opened, 2.0, true));
        QCOMPARE(opened->view().snapshot.frame, qint64(120));
        QCOMPARE(opened->view().snapshot.phase, RunPhase::Paused);

        SpaceView view;
        view.resize(700, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        QVERIFY(view.previewCircles().isEmpty());

        const double dpr = view.devicePixelRatioF();
        const double targetZoom = std::log2(20.0 * dpr / 60.0);
        QVERIFY(sendWheel(view, {0, qRound(targetZoom * 960.0)}));
        const auto frameView = attached.driver().view();
        const double scale = 60.0 * std::exp2(frameView.log2Zoom) / dpr;
        QVERIFY(scale > 10.0 && scale < 40.0);
        QVERIFY(checkOrthographicFrame(view, frameView.orientation, frameView.log2Zoom));

        constexpr int resolution = 2;
        constexpr double av = 7.25;
        constexpr double endTime = 2.0;
        const int expectedWaveCount = int(std::ceil(resolution * endTime * 60.0 / 60.0));
        QCOMPARE(int(frameView.snapshot.waves.size()), 4);
        QCOMPARE(int(frameView.roles.shells.size()), 4);
        QVERIFY(expectedWaveCount == 4);
        QCOMPARE(frameView.snapshot.sourceX, av * endTime);
        for (int k = 0; k < 4; ++k) {
            const auto &wave = frameView.snapshot.waves[static_cast<std::size_t>(k)];
            const double emissionTime = double(k) / resolution;
            QCOMPARE(wave.emission, qint64(k));
            QCOMPARE(wave.resolution, resolution);
            QVERIFY(std::abs(wave.emissionTime - emissionTime) < 1e-9);
            QVERIFY(std::abs(wave.centerX - av * emissionTime) < 1e-9);
            QVERIFY(std::abs(wave.radius - (endTime - emissionTime)) < 1e-9);
            const int impulse = k / resolution;
            const bool evenImpulse = impulse % 2 == 0;
            const bool boundary = k % resolution == 0;
            chaos::interaction::ShellRole expectedRole;
            if (complementary)
                expectedRole = evenImpulse ? chaos::interaction::ShellRole::Chosen
                                           : chaos::interaction::ShellRole::Paired;
            else
                expectedRole = (evenImpulse || boundary)
                                   ? chaos::interaction::ShellRole::Chosen
                                   : chaos::interaction::ShellRole::Hidden;
            QCOMPARE(frameView.roles.shells[static_cast<std::size_t>(k)], expectedRole);
        }
        QCOMPARE(frameView.roles.source, chaos::interaction::SourceRole::Chosen);
        QCOMPARE(view.jelenpontColor(), approvedTurquoise);

        const auto shellCenter = [&](int index) {
            const double emissionTime = double(index) / resolution;
            const double centerX = av * emissionTime;
            return independentProject(view.size(), dpr, frameView.orientation,
                                      frameView.log2Zoom, {centerX, 0.0, 0.0});
        };
        const QImage image = view.grab().toImage();
        const QColor background(3, 5, 12);
        if (complementary) {
            QVERIFY(chosenColorPixel(pixelAt(image, shellCenter(0))));
            QVERIFY(chosenColorPixel(pixelAt(image, shellCenter(1))));
            QVERIFY(pairedColorPixel(pixelAt(image, shellCenter(2))));
            QVERIFY(pairedColorPixel(pixelAt(image, shellCenter(3))));
        } else {
            QVERIFY(chosenColorPixel(pixelAt(image, shellCenter(0))));
            QVERIFY(chosenColorPixel(pixelAt(image, shellCenter(1))));
            QVERIFY(chosenColorPixel(pixelAt(image, shellCenter(2))));
            QCOMPARE(pixelAt(image, shellCenter(3)), background);
        }

        // Tight independent 20% opacity and fixed-light diffuse expectation.
        const QColor chosenColor(0x40, 0xE0, 0xD0);
        const QColor pairedColor(0xFF, 0x52, 0x63);
        const double firstRadius = (endTime - 0.0) * scale;
        const Vec3 firstWorldCenter{0.0, 0.0, 0.0};
        const QPointF firstCenter = shellCenter(0);
        const QPointF centerSample =
            firstCenter; // normal (0,0,1) at the shell center
        const QColor expectedCenter =
            expectedLitShellPixel(firstCenter, firstRadius, firstWorldCenter,
                                  frameView.orientation, centerSample, chosenColor);
        QVERIFY2(nearColor(pixelAt(image, firstCenter), expectedCenter, 5),
                 qPrintable(QStringLiteral("center actual %1 expected %2")
                                .arg(pixelAt(image, firstCenter).name(), expectedCenter.name())));
        const QPointF offCenter = firstCenter + QPointF(0.45 * firstRadius, -0.25 * firstRadius);
        const QColor expectedOff =
            expectedLitShellPixel(firstCenter, firstRadius, firstWorldCenter,
                                  frameView.orientation, offCenter, chosenColor);
        QVERIFY2(nearColor(pixelAt(image, offCenter), expectedOff, 5),
                 qPrintable(QStringLiteral("off-center actual %1 expected %2")
                                .arg(pixelAt(image, offCenter).name(), expectedOff.name())));
        QVERIFY(std::abs(pixelAt(image, firstCenter).green() -
                         pixelAt(image, offCenter).green()) >= 1);

        // Reciprocal palette selection recolors immediately without changing
        // the session view.
        view.setChosenColorIndex(5); // Coral chosen, Turquoise paired
        QCOMPARE(attached.driver().view().snapshot.revision, frameView.snapshot.revision);
        QCOMPARE(attached.driver().view().snapshot.frame, qint64(120));
        QCOMPARE(attached.driver().view().snapshot.phase, RunPhase::Paused);
        QCOMPARE(view.jelenpontColor(), pairedColor);
        const QImage swapped = view.grab().toImage();
        QVERIFY(pairedColorPixel(pixelAt(swapped, shellCenter(0))));
        QVERIFY(pairedColorPixel(pixelAt(swapped, shellCenter(1))));
        if (complementary) {
            QVERIFY(chosenColorPixel(pixelAt(swapped, shellCenter(2))));
            QVERIFY(chosenColorPixel(pixelAt(swapped, shellCenter(3))));
        } else {
            QVERIFY(pairedColorPixel(pixelAt(swapped, shellCenter(2))));
            QCOMPARE(pixelAt(swapped, shellCenter(3)), background);
        }
    }

    // Held endpoint matrix: resolution N x alternating x complementary.
    for (int level : {1, 2, 5, 10}) {
        for (bool alternating : {false, true}) {
            for (bool complementary : {false, true}) {
                QByteArray bytes("frame_handling = \"drop\"\npreview_count = 4\n");
                bytes += QByteArray("resolution = ") + QByteArray::number(level == 1 ? 1 : level) + "\n";
                bytes += QByteArray("alternating_existence = ") + (alternating ? "true" : "false") + "\n";
                bytes += "visible_phase_duration = 1\nimperceptible_phase_duration = 1\n";
                bytes += QByteArray("complementary_display = ") +
                         (complementary ? "true" : "false") + "\n";
                auto opened = openSession(bytes.constData());
                QVERIFY(opened);
                QVERIFY(runDropTo(*opened, 10.0, false));
                QCOMPARE(opened->view().snapshot.phase, RunPhase::Held);
                QCOMPARE(opened->view().snapshot.frame, qint64(600));
                QCOMPARE(opened->view().snapshot.resolution, level);

                SpaceView view;
                view.resize(160, 100);
                view.show();
                QVERIFY(QTest::qWaitForWindowExposed(&view));
                AttachedSession attached(view, std::move(*opened),
                                         [&view](const auto &frame, const auto &effects) {
                                             view.presentSessionView(frame, effects);
                                         });
                QCOMPARE(view.phase(), RunPhase::Held);
                QCOMPARE(view.simulationFrame(), qint64(600));
                QVERIFY(view.previewCircles().isEmpty());
                const auto frameView = attached.driver().view();
                QCOMPARE(frameView.snapshot.phase, RunPhase::Held);
                QCOMPARE(frameView.snapshot.frame, qint64(600));
                QCOMPARE(frameView.snapshot.resolution, level);
                QCOMPARE(frameView.snapshot.alternating, alternating);
                QCOMPARE(frameView.complementaryDisplay, complementary);
                QCOMPARE(frameView.snapshot.sourceX, 0.0);
                QVERIFY(checkOrthographicFrame(view, frameView.orientation, frameView.log2Zoom));

                const double dpr = view.devicePixelRatioF();
                const double targetZoom = std::log2(1000.0 * dpr / 60.0);
                QVERIFY(sendWheel(view, {0, qRound(targetZoom * 960.0)}));
                const auto zoomedView = attached.driver().view();
                const double scale = 60.0 * std::exp2(zoomedView.log2Zoom) / dpr;
                const double farthestCorner =
                    std::hypot(view.width() / 2.0, view.height() / 2.0);
                QVERIFY(scale / level > farthestCorner);
                QVERIFY(checkOrthographicFrame(view, zoomedView.orientation, zoomedView.log2Zoom));

                const int waveCount = 10 * level;
                QCOMPARE(int(frameView.snapshot.waves.size()), waveCount);
                QCOMPARE(int(frameView.roles.shells.size()), waveCount);
                int chosen = 0;
                int paired = 0;
                int hidden = 0;
                for (int k = 0; k < waveCount; ++k) {
                    const auto &wave = frameView.snapshot.waves[static_cast<std::size_t>(k)];
                    const double emissionTime = double(k) / level;
                    QCOMPARE(wave.emission, qint64(k));
                    QCOMPARE(wave.resolution, level);
                    QVERIFY(std::abs(wave.emissionTime - emissionTime) < 1e-9);
                    QVERIFY(std::abs(wave.centerX) < 1e-9);
                    QVERIFY(std::abs(wave.radius - (10.0 - emissionTime)) < 1e-9);
                    QVERIFY(wave.radius > 0.0);
                    const int impulse = k / level;
                    const bool evenImpulse = impulse % 2 == 0;
                    const bool boundary = k % level == 0;
                    chaos::interaction::ShellRole expectedRole;
                    if (!alternating)
                        expectedRole = chaos::interaction::ShellRole::Chosen;
                    else if (complementary)
                        expectedRole = evenImpulse ? chaos::interaction::ShellRole::Chosen
                                                   : chaos::interaction::ShellRole::Paired;
                    else
                        expectedRole = (evenImpulse || boundary)
                                           ? chaos::interaction::ShellRole::Chosen
                                           : chaos::interaction::ShellRole::Hidden;
                    const auto actualRole =
                        frameView.roles.shells[static_cast<std::size_t>(k)];
                    QCOMPARE(actualRole, expectedRole);
                    if (actualRole == chaos::interaction::ShellRole::Chosen)
                        ++chosen;
                    else if (actualRole == chaos::interaction::ShellRole::Paired)
                        ++paired;
                    else
                        ++hidden;
                }
                if (!alternating) {
                    QCOMPARE(chosen, 10 * level);
                    QCOMPARE(paired, 0);
                    QCOMPARE(hidden, 0);
                } else if (complementary) {
                    QCOMPARE(chosen, 5 * level);
                    QCOMPARE(paired, 5 * level);
                    QCOMPARE(hidden, 0);
                } else {
                    QCOMPARE(chosen, 5 * (level + 1));
                    QCOMPARE(paired, 0);
                    QCOMPARE(hidden, 5 * (level - 1));
                }
                QCOMPARE(frameView.roles.source, chaos::interaction::SourceRole::Chosen);

                // Every shell covers the viewport (the outermost shell is the
                // required covering surface); composite them independently with
                // 20% opacity and the fixed light (4, 6, 8) in paint order.
                const QPointF sample(20.0, 50.0);
                const QPointF center(80.0, 50.0);
                const Vec3 lightView =
                    rotate(zoomedView.orientation, normalized({4.0, 6.0, 8.0}));
                double composite[3] = {3.0, 5.0, 12.0};
                for (int k = waveCount - 1; k >= 0; --k) {
                    const double emissionTime = double(k) / level;
                    const double radius = (10.0 - emissionTime) * scale;
                    QVERIFY(radius >= farthestCorner);
                    const int impulse = k / level;
                    const bool evenImpulse = impulse % 2 == 0;
                    const bool boundary = k % level == 0;
                    const bool chosen =
                        !alternating ||
                        (complementary ? evenImpulse : (evenImpulse || boundary));
                    if (alternating && !complementary && !chosen)
                        continue;
                    const QColor color = chosen ? QColor(0x40, 0xE0, 0xD0)
                                                : QColor(0xFF, 0x52, 0x63);
                    const double dx = sample.x() - center.x();
                    const double dy = sample.y() - center.y();
                    const double nx = dx / radius;
                    const double ny = -dy / radius;
                    const double nz = std::sqrt(std::max(0.0, 1.0 - nx * nx - ny * ny));
                    const double cosine =
                        std::max(-1.0, std::min(1.0, nx * lightView.x + ny * lightView.y +
                                                              nz * lightView.z));
                    const double shade = 1.0 - 0.36 + 0.36 * cosine;
                    const double channels[3] = {double(color.red()), double(color.green()),
                                                double(color.blue())};
                    for (int c = 0; c < 3; ++c)
                        composite[c] = composite[c] * 0.8 + channels[c] * shade * 0.2;
                }
                const QColor expectedPixel(qRound(composite[0]), qRound(composite[1]),
                                           qRound(composite[2]));
                const QColor actualPixel = pixelAt(view, sample);
                QVERIFY2(nearColor(actualPixel, expectedPixel, 6),
                         qPrintable(QStringLiteral("covering actual %1 expected %2 level %3")
                                        .arg(actualPixel.name(), expectedPixel.name())
                                        .arg(level)));
            }
        }
    }

    // Stopped, running, paused and held preview visibility derived from the view.
    {
        auto held = openSession(dropConfig);
        QVERIFY(held);
        QVERIFY(runDropTo(*held, 10.0, false));
        QCOMPARE(held->view().snapshot.phase, RunPhase::Held);
        QCOMPARE(held->view().snapshot.frame, qint64(600));
        SpaceView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*held),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        QVERIFY(view.previewCircles().isEmpty());
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(600));
        const double scale = 1.0;
        const double zoom = std::log2(scale * view.devicePixelRatioF() / 60.0);
        QVERIFY(sendWheel(view, {0, qRound(zoom * 960.0)}));
        const auto frameView = attached.driver().view();
        QVERIFY(std::abs(60.0 * std::exp2(frameView.log2Zoom) /
                             view.devicePixelRatioF() -
                         scale) < 0.2);
        const QPointF origin = independentProject(view.size(), view.devicePixelRatioF(),
                                                  frameView.orientation, frameView.log2Zoom,
                                                  {0.0, 0.0, 0.0});
        const QColor pixel = pixelAt(view, origin + QPointF(30, 0));
        QCOMPARE(pixel, QColor(3, 5, 12));
    }
}

} // namespace

void sessionInputRouting() { sessionInputRoutingImpl(); }
void sessionCameraPhases() { sessionCameraPhasesImpl(); }
void sessionCommandPath() { sessionCommandPathImpl(); }
void sessionCoherentPresentation() { sessionCoherentPresentationImpl(); }
