// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"
#include "colors.h"
#include "emission.h"
#include "gui/session-driver.h"
#include "run-controls.h"
#include "space-view.h"

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QSlider>
#include <QTest>
#include <QToolButton>
#include <QWheelEvent>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace {

using chaos::interaction::HitTarget;
using chaos::interaction::PointerAction;
using chaos::interaction::PointerButton;
using chaos::interaction::PointerInput;
using chaos::interaction::RunPhase;
using chaos::interaction::Session;
using chaos::interaction::SessionEffects;
using chaos::interaction::SessionInput;
using chaos::interaction::SessionOutcome;
using chaos::interaction::WheelInput;

constexpr const char *dropConfig =
    "frame_handling = \"drop\"\n"
    "resolution = 2\n"
    "preview_count = 4\n"
    "alternating_existence = true\n"
    "visible_phase_duration = 1\n"
    "imperceptible_phase_duration = 1\n"
    "complementary_display = false\n";

constexpr const char *dropAlignedConfig =
    "frame_handling = \"drop\"\n"
    "resolution = 2\n"
    "preview_count = 3\n"
    "alternating_existence = true\n"
    "visible_phase_duration = 1\n"
    "imperceptible_phase_duration = 1\n"
    "complementary_display = true\n";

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

bool startSession(Session &session)
{
    const auto result = session.dispatch(SessionInput::toggle(), std::chrono::nanoseconds{0});
    return result.outcome == SessionOutcome::Applied &&
           session.view().snapshot.phase == RunPhase::Running;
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

void sendWheel(SpaceView &view, QPoint angle, QPoint pixel = {})
{
    const QPoint pos = view.rect().center();
    QWheelEvent event(pos, view.mapToGlobal(pos), pixel, angle, Qt::NoButton,
                      Qt::NoModifier, Qt::ScrollUpdate, false);
    QApplication::sendEvent(&view, &event);
}

QPointF projectLogical(const SpaceView &view, const QVector3D &world)
{
    const auto scene = view.frame();
    if (!scene)
        return {};
    const QVector3D ndc = (scene->projection * scene->worldToView).map(world);
    return QPointF((1.0 + ndc.x()) * view.width() / 2.0,
                   (1.0 - ndc.y()) * view.height() / 2.0);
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

bool focusRingVisible(QWidget *popup, QWidget *control)
{
    const QImage image = popup->grab().toImage();
    const double scale = image.devicePixelRatio();
    const QRect geometry(control->mapTo(popup, QPoint(0, 0)), control->size());
    const QPoint logical(geometry.x() + geometry.width() / 2, geometry.y() - 2);
    const QColor color = image.pixelColor(qRound(logical.x() * scale),
                                          qRound(logical.y() * scale));
    return color.red() < 140 && color.green() > 160 && color.blue() > 160;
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
    // Source click/drag and wheel routing through the session in stopped mode.
    {
        SpaceView view;
        view.resize(600, 480);
        QVERIFY(!view.frame() || view.frame()->pointPositionWorld == QVector3D(0, 0, 0));
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto clock = EmissionClock::open(view, dropConfig);
        QVERIFY(clock);
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        QVERIFY(sourcePopup && resolutionPopup);
        QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());

        const QPoint source(view.width() / 2, view.height() / 2);
        const auto initial = *view.frame();
        const QImage initialImage = view.grab().toImage();

        sendWheel(view, {0, 0});
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.frame()->projection, initial.projection);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);

        sendWheel(view, {0, 120});
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QVERIFY(view.frame()->projection != initial.projection);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);

        // Below-threshold source press/move/release opens the popup once.
        QTest::mousePress(&view, Qt::LeftButton, {}, source);
        QTest::mouseMove(&view, source + QPoint(QApplication::startDragDistance() - 1, 0));
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        const QPoint sourceOpened = sourcePopup->pos();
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

        // Degenerate pointer input does not orbit.
        {
            const auto before = *view.frame();
            QMouseEvent nanMove(QEvent::MouseMove,
                                QPointF(std::numeric_limits<double>::quiet_NaN(),
                                        std::numeric_limits<double>::quiet_NaN()),
                                QPointF(view.mapToGlobal(view.rect().center())),
                                Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(&view, &nanMove);
            QCOMPARE(view.frame()->worldToView, before.worldToView);
            QCOMPARE(view.frame()->projection, before.projection);
        }
        QVERIFY(view.grab().toImage() != QImage());
        Q_UNUSED(initialImage);
    }

    // Right-click resolution requests, overlay consumption and hit targets.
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

        const auto initial = *view.frame();
        const QPoint source(view.width() / 2, view.height() / 2);
        QTest::mouseClick(&view, Qt::RightButton, {}, {40, 40});
        QVERIFY(resolutionPopup->isVisible());
        QVERIFY(!sourcePopup->isVisible());
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);
        const QPoint resolutionOpened = resolutionPopup->pos();
        QTest::mouseClick(&view, Qt::RightButton, {}, {420, 460});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);
        QVERIFY(!resolutionPopup->isVisible());

        // Right-click on the source hit target also requests resolution.
        QTest::mouseClick(&view, Qt::RightButton, {}, source);
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.simulationFrame(), qint64(0));
        const QPoint sourceResolutionOpened = resolutionPopup->pos();

        // Right-click on popup surface and control bar is ignored.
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
        auto *play = controls.findChild<QToolButton *>("play");
        QVERIFY(play);
        QTest::mouseClick(play, Qt::RightButton);
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.phase(), RunPhase::Stopped);

        // Source popup stays open and fixed while resolution opens and is used.
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        const QPoint sourceOpened = sourcePopup->pos();
        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 420});
        QVERIFY(sourcePopup->isVisible());
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QTest::mouseClick(segment5, Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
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
        QCOMPARE(sourcePopup->pos(), sourceOpened);

        // Outside click closes both and still starts an orbit drag.
        QTest::mousePress(&view, Qt::LeftButton, {}, {750 - 20, 20});
        QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
        QTest::mouseMove(&view, {600, 90});
        QVERIFY(view.frame()->worldToView != beforeOverlay.worldToView);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {600, 90});
    }

    // Hit target follows the session FrameView projection after a camera change.
    {
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        QVERIFY(setStoppedAv(*opened, 7.25));
        QVERIFY(runDropTo(*opened, 2.0, true));
        QCOMPARE(opened->view().snapshot.frame, qint64(120));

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

        const QPointF projected =
            projectLogical(view,
                           QVector3D(static_cast<float>(attached.driver().view().snapshot.sourceX),
                                     0.0f, 0.0f));
        QTest::mouseClick(&view, Qt::LeftButton, {}, projected.toPoint());
        QVERIFY(sourcePopup->isVisible());
        QVERIFY(view.jelenpontColor() == view.chosenColor() ||
                view.jelenpontColor() == view.complementaryColor());
        QTest::keyClick(sourcePopup, Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());

        const QPoint oldPoint = projected.toPoint();
        const auto beforeOrbit = attached.driver().view();
        QTest::mousePress(&view, Qt::LeftButton, {}, {40, 40});
        QTest::mouseMove(&view, {220, 130});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {220, 130});
        const auto afterView = attached.driver().view();
        QVERIFY(afterView.orientation.x != beforeOrbit.orientation.x ||
                afterView.orientation.y != beforeOrbit.orientation.y ||
                afterView.orientation.z != beforeOrbit.orientation.z);
        QCOMPARE(afterView.snapshot.frame, qint64(120));
        QCOMPARE(afterView.snapshot.phase, RunPhase::Paused);

        const QPointF movedPoint =
            projectLogical(view, QVector3D(static_cast<float>(afterView.snapshot.sourceX), 0.0f,
                                           0.0f));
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
    };
    const PhaseCase cases[]{
        {"stopped", 0.0, false},
        {"running", 0.0, false},
        {"paused", 2.0, true},
        {"held", 10.0, false},
    };

    for (const PhaseCase &phaseCase : cases) {
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        if (QString::fromLatin1(phaseCase.name) == QStringLiteral("stopped")) {
            // Already Stopped at frame 0.
        } else if (QString::fromLatin1(phaseCase.name) == QStringLiteral("running")) {
            QVERIFY(startSession(*opened));
            QCOMPARE(opened->view().snapshot.phase, RunPhase::Running);
            QCOMPARE(opened->view().snapshot.frame, qint64(0));
        } else {
            QVERIFY(runDropTo(*opened, phaseCase.seconds, phaseCase.pause));
        }
        const auto expected = opened->view().snapshot;

        SpaceView view;
        view.resize(520, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        const auto before = attached.driver().view();
        const auto beforeWake = attached.driver().pendingWakeToken();
        const auto beforeFrame = *view.frame();
        const auto beforeRevision = before.snapshot.revision;

        // Orbit and zoom work in every phase without touching simulation state.
        QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
        QTest::mouseMove(&view, {140, 90});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {140, 90});
        const auto afterOrbit = attached.driver().view();
        QVERIFY(afterOrbit.orientation.x != before.orientation.x ||
                afterOrbit.orientation.y != before.orientation.y ||
                afterOrbit.orientation.z != before.orientation.z);
        QVERIFY(view.frame()->worldToView != beforeFrame.worldToView);
        QCOMPARE(afterOrbit.snapshot.phase, expected.phase);
        QCOMPARE(afterOrbit.snapshot.frame, expected.frame);
        QCOMPARE(afterOrbit.snapshot.revision, beforeRevision);
        QCOMPARE(view.simulationFrame(), expected.frame);
        QCOMPARE(view.phase(), expected.phase);
        QCOMPARE(attached.driver().pendingWakeToken(), beforeWake);

        const auto beforeWheel = *view.frame();
        sendWheel(view, {0, 120});
        const auto afterWheel = attached.driver().view();
        QVERIFY(afterWheel.log2Zoom != afterOrbit.log2Zoom);
        QVERIFY(view.frame()->projection != beforeWheel.projection);
        QCOMPARE(view.frame()->worldToView, beforeWheel.worldToView);
        QCOMPARE(afterWheel.snapshot.revision, beforeRevision);
        QCOMPARE(afterWheel.snapshot.frame, expected.frame);
        QCOMPARE(afterWheel.snapshot.phase, expected.phase);
        QVERIFY(!attached.driver().pendingWakeToken().has_value());
        QVERIFY(!attached.driver().pendingPaintToken().has_value());

        if (QString::fromLatin1(phaseCase.name) == QStringLiteral("stopped") ||
            QString::fromLatin1(phaseCase.name) == QStringLiteral("held")) {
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
        chaos::interaction::RunPhase phase = chaos::interaction::RunPhase::Stopped;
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
    const auto initial = attached.driver().view().snapshot;
    QCOMPARE(view.previewCircles().size(), 4);

    // Legacy synthetic setters stay inert on a session-backed view.
    view.setSimulationFrame(600);
    view.setPhase(RunPhase::Held);
    view.setPreviewCount(3);
    view.setAlternatingEnabled(false);
    view.setComplementaryDisplayEnabled(true);
    QCOMPARE(view.simulationFrame(), initial.frame);
    QCOMPARE(view.phase(), initial.phase);
    QCOMPARE(view.previewCircles().size(), 4);
    QCOMPARE(view.alternatingEnabled(), initial.alternating);
    QCOMPARE(view.complementaryDisplayEnabled(), false);
    QCOMPARE(attached.driver().view().snapshot.revision, initial.revision);
    QVERIFY(records.empty());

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
    QVERIFY(attached.driver().view().snapshot.revision >
            afterOpenRevision);
    QVERIFY(records.back().repaint);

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

    // Desktop run controls drive the same session-backed lifecycle.
    SpaceView controlView;
    controlView.resize(520, 400);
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
    const qint64 pausedFrame = controlView.simulationFrame();
    controlView.setSimulationFrame(600);
    controlView.setPhase(RunPhase::Held);
    QCOMPARE(controlView.simulationFrame(), pausedFrame);
    QCOMPARE(controlView.phase(), RunPhase::Paused);
    QTest::mouseClick(stop, Qt::LeftButton);
    QCOMPARE(clock->phase(), RunPhase::Stopped);
    QCOMPARE(controlView.phase(), RunPhase::Stopped);
    QCOMPARE(controlView.simulationFrame(), qint64(0));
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
        const QColor chosen = QColor(0xFF, 0x6C, 0x05);
        QCOMPARE(view.chosenColor(), chosen);

        const auto circles = view.previewCircles();
        QCOMPARE(circles.size(), 3);
        const QPointF origin = projectLogical(view, QVector3D());
        const auto scene = view.frame();
        QVERIFY(scene);
        const QVector3D xAxis = scene->worldToView.mapVector(QVector3D(1, 0, 0));
        for (int i = 0; i < circles.size(); ++i) {
            const double radius = 30.0 * (i + 1) / 3.0;
            const QPointF expectedCenter =
                origin - QPointF(xAxis.x(), -xAxis.y()) * (0.5 * radius);
            QVERIFY(std::abs(circles[i].radius - radius) < 1e-6);
            QVERIFY((circles[i].center - expectedCenter).manhattanLength() < 1e-6);
        }

        // Ring uses the chosen color at 65% opacity over the background.
        const QPointF ringTop(circles[0].center.x(), circles[0].center.y() - circles[0].radius);
        const QImage stoppedImage = view.grab().toImage();
        int bestRed = 0;
        int bestBlue = 0;
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                const QColor pixel = pixelAt(stoppedImage, ringTop + QPointF(dx, dy));
                bestRed = std::max(bestRed, pixel.red());
                bestBlue = std::max(bestBlue, pixel.blue());
            }
        }
        QVERIFY(bestRed > bestBlue + 40);

        // Orbiting the stopped view rotates the preview family axis with the camera.
        QTest::mousePress(&view, Qt::LeftButton, {}, {15, 15});
        QTest::mouseMove(&view, {90, 60});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 60});
        const auto rotated = view.frame();
        QVERIFY(rotated);
        const QVector3D rotatedAxis = rotated->worldToView.mapVector(QVector3D(1, 0, 0));
        const QList<PreviewCircle> rotatedCircles = view.previewCircles();
        QCOMPARE(rotatedCircles.size(), 3);
        for (int i = 0; i < rotatedCircles.size(); ++i) {
            const double radius = 30.0 * (i + 1) / 3.0;
            const QPointF expectedCenter =
                projectLogical(view, QVector3D()) -
                QPointF(rotatedAxis.x(), -rotatedAxis.y()) * (0.5 * radius);
            QVERIFY((rotatedCircles[i].center - expectedCenter).manhattanLength() < 1e-4);
        }

        // Starting a run hides the preview immediately at frame 0.
        attached.driver().toggle();
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QVERIFY(view.previewCircles().isEmpty());
        const QImage runningImage = view.grab().toImage();
        const QPointF probe(circles[0].center.x(), circles[0].center.y() - circles[0].radius);
        QVERIFY(pixelAt(runningImage, probe) == QColor(3, 5, 12));
        attached.driver().stop();
        QVERIFY(!view.previewCircles().isEmpty());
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

        // Set a known zoom (about 20 logical pixels per world unit) through
        // the session wheel path and derive expectations from the same view.
        const double dpr = view.devicePixelRatioF();
        const double targetZoom = std::log2(20.0 * dpr / 60.0);
        sendWheel(view, {0, qRound(targetZoom * 960.0)});
        const auto frameView = attached.driver().view();
        const double scale = 60.0 * std::exp2(frameView.log2Zoom) / dpr;
        QVERIFY(scale > 10.0 && scale < 40.0);
        QCOMPARE(frameView.snapshot.waves.size(), std::size_t(4));
        QCOMPARE(frameView.roles.shells.size(), std::size_t(4));
        const std::vector<chaos::interaction::ShellRole> expectedRoles =
            complementary
                ? std::vector<chaos::interaction::ShellRole>{
                      chaos::interaction::ShellRole::Chosen,
                      chaos::interaction::ShellRole::Chosen,
                      chaos::interaction::ShellRole::Paired,
                      chaos::interaction::ShellRole::Paired}
                : std::vector<chaos::interaction::ShellRole>{
                      chaos::interaction::ShellRole::Chosen,
                      chaos::interaction::ShellRole::Chosen,
                      chaos::interaction::ShellRole::Chosen,
                      chaos::interaction::ShellRole::Hidden};
        for (std::size_t i = 0; i < expectedRoles.size(); ++i)
            QCOMPARE(frameView.roles.shells[i], expectedRoles[i]);
        QCOMPARE(frameView.roles.source, chaos::interaction::SourceRole::Chosen);
        QCOMPARE(view.jelenpontColor(), view.chosenColor());

        const QPointF origin = projectLogical(view, QVector3D());
        const auto shellCenter = [&](std::size_t index) {
            const auto &wave = frameView.snapshot.waves[index];
            return QPointF(origin.x() + wave.centerX * scale, origin.y());
        };
        const auto grab = [&] { return view.grab().toImage(); };

        const QImage image = grab();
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

        // 20% opacity and diffuse shading on the first chosen shell.
        const auto &firstWave = frameView.snapshot.waves[0];
        const double firstRadius = firstWave.radius * scale;
        const QColor centerPixel = pixelAt(image, shellCenter(0));
        QVERIFY(centerPixel.green() < 150);
        QVERIFY(centerPixel.green() > background.green() + 5);
        int minChannel = 255;
        int maxChannel = 0;
        for (const QPointF &offset :
             {QPointF(0, 0), QPointF(0.6 * firstRadius, 0),
              QPointF(-0.6 * firstRadius, 0), QPointF(0, 0.6 * firstRadius),
              QPointF(0, -0.6 * firstRadius)}) {
            const QColor sample = pixelAt(image, shellCenter(0) + offset);
            minChannel = std::min(minChannel, sample.green());
            maxChannel = std::max(maxChannel, sample.green());
        }
        QVERIFY(maxChannel - minChannel >= 2);
        QVERIFY(maxChannel < 170);

        // Reciprocal palette selection recolors immediately without changing
        // the session view.
        view.setChosenColorIndex(5); // Coral chosen, Turquoise paired
        QCOMPARE(attached.driver().view().snapshot.revision, frameView.snapshot.revision);
        QCOMPARE(attached.driver().view().snapshot.frame, qint64(120));
        QCOMPARE(attached.driver().view().snapshot.phase, RunPhase::Paused);
        QCOMPARE(view.jelenpontColor(), Colors::chosenColor(5));
        const QImage swapped = grab();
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
        sendWheel(view, {0, qRound(zoom * 960.0)});
        QVERIFY(std::abs(60.0 * std::exp2(attached.driver().view().log2Zoom) /
                             view.devicePixelRatioF() -
                         scale) < 0.2);
        const QColor pixel = pixelAt(view, projectLogical(view, QVector3D()) + QPointF(30, 0));
        QCOMPARE(pixel, QColor(3, 5, 12));
    }
}

} // namespace

void sessionInputRouting() { sessionInputRoutingImpl(); }
void sessionCameraPhases() { sessionCameraPhasesImpl(); }
void sessionCommandPath() { sessionCommandPathImpl(); }
void sessionCoherentPresentation() { sessionCoherentPresentationImpl(); }
