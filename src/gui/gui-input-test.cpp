// Created by GPT-6.3 Astra; split by topic for story 4.1 by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "gui-test-support.h"
#include "../interaction/internal/camera.h"
#include "../interaction/internal/input.h"

void sessionInputRouting();
void sessionCameraPhases();
void sessionCommandPath();
void sessionCoherentPresentation();

class GuiInputTest : public QObject
{
    Q_OBJECT

private slots:
    void sessionInputRoutingTest() { sessionInputRouting(); }
    void sessionCameraPhasesTest() { sessionCameraPhases(); }
    void sessionCommandPathTest() { sessionCommandPath(); }
    void sessionCoherentPresentationTest() { sessionCoherentPresentation(); }
    void previewAndGestures()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setPreviewCount(3);
        const auto three = view.grab().toImage();
        view.setPreviewCount(4);
        const auto four = view.grab().toImage();
        view.setPreviewCount(5);
        const auto five = view.grab().toImage();
        QVERIFY(three != four && four != five && three != five);
        view.setPreviewCount(4);
        view.setAv(1);
        const auto tangent = view.grab().toImage();
        const auto scale = tangent.devicePixelRatio();
        const auto sample = [&](const QImage &image, int dx, int dy) {
            return image.pixelColor(qRound((250 + dx) * scale), qRound((200 + dy) * scale)).green();
        };
        const auto maxGreen = [&](const QImage &image, int dx, int dy) {
            int result = 0;
            for (int oy = -2; oy <= 2; ++oy)
                for (int ox = -2; ox <= 2; ++ox)
                    result = std::max(result, sample(image, dx + ox, dy + oy));
            return result;
        };
        const int background = view.frame()->background.green();
        QVERIFY(std::max(sample(four, 29, 0), sample(four, 30, 0)) >
                std::max(sample(tangent, 29, 0), sample(tangent, 30, 0)) + 10);
        QVERIFY(maxGreen(four, 0, -30) > background + 10);
        QVERIFY(maxGreen(tangent, -30, -30) > background + 10);
        view.setAv(0.5);
        const auto half = view.grab().toImage();
        QVERIFY(maxGreen(half, -15, -30) > background + 10);
        QVERIFY(sample(half, 0, -30) < background + 10);
        view.setAv(7.25);
        QVERIFY(view.grab().toImage() != tangent);
        view.setAv(-1);
        QCOMPARE(view.av(), 7.25);
        QTest::mousePress(&view, Qt::LeftButton, {}, {250, 200});
        QTest::mouseMove(&view, {290, 200});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {290, 200});
        auto *popup = view.findChild<QWidget *>("source-popup");
        QVERIFY(popup && !popup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        QVERIFY(popup->isVisible());
        auto *close = view.findChild<QToolButton *>("source-close");
        QTest::mouseClick(close, Qt::LeftButton);
        QVERIFY(!popup->isVisible());
        view.setPhase(RunPhase::Running);
        const QImage running = view.grab().toImage();
        QVERIFY(running != five);
        view.setPhase(RunPhase::Paused);
        QCOMPARE(view.grab().toImage(), running);
    }
    void liveInputAndBackground()
    {
        ObservedView view;
        view.resize(320, 240);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const auto initial = *view.frame();
        QVERIFY(!initial.shadowsEnabled);
        const QImage before = view.grab().toImage();
        QVERIFY(!before.isNull());
        const QColor color = before.pixelColor(0, 0);
        QVERIFY(color.red() < color.blue() && color.green() < color.blue());
        QVERIFY(color.blue() <= 16 && color.alpha() == 255);
        QCOMPARE(color, initial.background);
        checkFixedPoint(view);

        QTest::mousePress(&view, Qt::LeftButton, {}, {160, 120});
        int paints = view.paints;
        QTest::mouseMove(&view, {240, 120});
        const auto dragged = *view.frame();
        const auto eyeBefore = initial.worldToView.inverted().map(QVector3D());
        const auto eyeAfter = dragged.worldToView.inverted().map(QVector3D());
        QVERIFY(eyeAfter.x() != eyeBefore.x());
        QCOMPARE(eyeAfter.length(), eyeBefore.length());
        QCOMPARE(dragged.lightPositionWorld, initial.lightPositionWorld);
        checkProjection(view);
        QTRY_VERIFY(view.paints > paints);
        checkFixedPoint(view);
        const auto rotated = view.grab().toImage();
        QVERIFY(rotated != before);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {240, 120});

        paints = view.paints;
        scroll(view, {0, 120});
        const auto zoomed = *view.frame();
        QVERIFY(zoomed.projection != dragged.projection);
        QCOMPARE(zoomed.worldToView, dragged.worldToView);
        QCOMPARE(zoomed.lightPositionWorld, initial.lightPositionWorld);
        QVERIFY(!zoomed.shadowsEnabled);
        checkProjection(view);
        QTRY_VERIFY(view.paints > paints);
        QCOMPARE(view.grab().toImage(), rotated);
    }
    void fixedPointAcrossZoomAndResize()
    {
        FixtureView view;
        view.resize(320, 240);
        for (int delta : {0, 960, -1920, 1000000, -1000000}) {
            scroll(view, {0, delta});
            checkFixedPoint(view);
        }
        view.resize(241, 321);
        checkFixedPoint(view);
    }
    void cameraEngineParity()
    {
        constexpr double tolerance = 1e-5;
        const auto compareOrientation = [&](const SpaceView &view,
                                            const chaos::interaction::Camera &camera) {
            const auto scene = view.frame();
            QVERIFY(scene);
            const chaos::interaction::Quaternion &q = camera.orientation;
            QVERIFY(std::abs(std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z) - 1.0) <=
                    tolerance);
            const QQuaternion pure(q.w, q.x, q.y, q.z);
            for (const QVector3D &basis :
                 {QVector3D(1, 0, 0), QVector3D(0, 1, 0), QVector3D(0, 0, 1)}) {
                const QVector3D live = scene->worldToView.mapVector(basis);
                const QVector3D expected = pure.rotatedVector(basis);
                QVERIFY((live - expected).length() <= tolerance);
            }
        };
        const auto compareZoom = [&](const SpaceView &view,
                                     const chaos::interaction::Camera &camera) {
            const double expectedScale =
                60.0 * std::exp2(camera.log2Zoom) / view.devicePixelRatioF();
            QVERIFY(std::abs(std::log2(horizontalScale(view) / expectedScale)) <= tolerance);
        };
        const auto input = [](chaos::interaction::PointerAction action,
                              chaos::interaction::PointerButton changed,
                              chaos::interaction::PointerButton held, double x, double y,
                              chaos::interaction::HitTarget target, double threshold) {
            return chaos::interaction::PointerInput{action, changed, held, x, y, target,
                                                    threshold};
        };
        const auto left = chaos::interaction::PointerButton::Left;
        const auto none = chaos::interaction::PointerButton::None;
        const auto scene = chaos::interaction::HitTarget::Scene;
        const auto source = chaos::interaction::HitTarget::Source;
        const int dragThreshold = QApplication::startDragDistance();
        const double threshold = dragThreshold;
        const int belowOffset = std::min(dragThreshold - 1, 11);

        // Orbit parity: background drag (scene target) and source threshold
        // crossing share the same quaternion policy as the live Qt handler.
        FixtureView orbitView;
        orbitView.resize(400, 400);
        chaos::interaction::InputEngine orbitEngine;
        QTest::mousePress(&orbitView, Qt::LeftButton, {}, {10, 10});
        orbitEngine.dispatch(input(chaos::interaction::PointerAction::Press, left, left,
                                   10, 10, scene, threshold));
        for (QPoint point : {QPoint(190, 190), QPoint(370, 370)}) {
            QTest::mouseMove(&orbitView, point);
            orbitEngine.dispatch(input(chaos::interaction::PointerAction::Move, none, left,
                                       point.x(), point.y(), scene, threshold));
            compareOrientation(orbitView, orbitEngine.camera());
        }
        QTest::mouseRelease(&orbitView, Qt::LeftButton, {}, {370, 370});
        orbitEngine.dispatch(input(chaos::interaction::PointerAction::Release, left, none,
                                   370, 370, scene, threshold));
        compareOrientation(orbitView, orbitEngine.camera());

        // Wheel parity across angle, horizontal/zero no-op, pixel fallback and
        // both clamps.
        FixtureView wheelView;
        wheelView.resize(500, 400);
        chaos::interaction::InputEngine wheelEngine;
        struct WheelCase
        {
            QPoint angle;
            QPoint pixel;
        };
        const std::array<WheelCase, 11> wheelCases{{
            {{0, 120}, {}},
            {{120, 0}, {}},
            {{}, {}},
            {{}, {0, -10}},
            {{}, {10, 0}},
            {{0, 120}, {0, -10}},
            {{120, 0}, {0, 10}},
            {{0, 1000000}, {}},
            {{0, -120}, {}},
            {{0, -1000000}, {}},
            {{0, 120}, {}},
        }};
        for (const WheelCase &wheelCase : wheelCases) {
            scroll(wheelView, wheelCase.angle, wheelCase.pixel);
            wheelEngine.dispatchWheel(chaos::interaction::WheelInput{
                double(wheelCase.angle.x()), double(wheelCase.angle.y()),
                double(wheelCase.pixel.x()), double(wheelCase.pixel.y())});
            compareZoom(wheelView, wheelEngine.camera());
            compareOrientation(wheelView, wheelEngine.camera());
        }

        // Source threshold parity: below-threshold move keeps the click and
        // opens the popup on release; crossing orbits the full press delta and
        // suppresses the popup.
        FixtureView clickView;
        clickView.resize(500, 400);
        clickView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&clickView));
        auto *sourcePopup = clickView.findChild<QWidget *>("source-popup");
        QVERIFY(sourcePopup && !sourcePopup->isVisible());
        chaos::interaction::InputEngine clickEngine;
        const QPoint sourceCenter(250, 200);
        QTest::mousePress(&clickView, Qt::LeftButton, {}, sourceCenter);
        clickEngine.dispatch(input(chaos::interaction::PointerAction::Press, left, left,
                                   250, 200, source, threshold));
        const QPoint belowPoint = sourceCenter + QPoint(belowOffset, 0);
        QTest::mouseMove(&clickView, belowPoint);
        const auto below = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Move, none, left, 250 + belowOffset,
                  200, source, threshold));
        QVERIFY(!below.cameraChanged);
        compareOrientation(clickView, clickEngine.camera());
        QTest::mouseRelease(&clickView, Qt::LeftButton, {}, belowPoint);
        const auto clickRelease = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Release, left, none,
                  250 + belowOffset, 200, source, threshold));
        QVERIFY(clickRelease.requestSourcePopup);
        QVERIFY(sourcePopup->isVisible());
        clickView.closeSourcePopup();
        QVERIFY(!sourcePopup->isVisible());

        QTest::mousePress(&clickView, Qt::LeftButton, {}, sourceCenter);
        clickEngine.dispatch(input(chaos::interaction::PointerAction::Press, left, left,
                                   250, 200, source, threshold));
        const QPoint crossingPoint = sourceCenter + QPoint(dragThreshold, 0);
        QTest::mouseMove(&clickView, sourceCenter + QPoint(belowOffset, 0));
        clickEngine.dispatch(input(chaos::interaction::PointerAction::Move, none, left,
                                   250 + belowOffset, 200, source, threshold));
        QTest::mouseMove(&clickView, crossingPoint);
        const auto crossing = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Move, none, left,
                  250 + dragThreshold, 200, source, threshold));
        QVERIFY(crossing.cameraChanged);
        compareOrientation(clickView, clickEngine.camera());
        QTest::mouseRelease(&clickView, Qt::LeftButton, {}, crossingPoint);
        const auto dragRelease = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Release, left, none,
                  250 + dragThreshold, 200, source, threshold));
        QVERIFY(!dragRelease.requestSourcePopup);
        QVERIFY(!sourcePopup->isVisible());
        compareOrientation(clickView, clickEngine.camera());

        clickView.hide();
        orbitView.hide();
        wheelView.hide();
    }
    void diagonalOrbitIgnoresEventCoalescing()
    {
        FixtureView single, split;
        const auto initialEye = single.frame()->worldToView.inverted().map(QVector3D());
        for (auto *view : {&single, &split}) {
            view->resize(400, 400);
            QTest::mousePress(view, Qt::LeftButton, {}, {10, 10});
            if (view == &split)
                QTest::mouseMove(view, {190, 190});
            QTest::mouseMove(view, {370, 370});
            QTest::mouseRelease(view, Qt::LeftButton, {}, {370, 370});
        }

        const auto one = single.frame()->worldToView;
        const auto two = split.frame()->worldToView;
        QVERIFY((one.inverted().map(QVector3D()) - initialEye).length() > 1e-4f);
        for (int i = 0; i < 16; ++i)
            QVERIFY(std::abs(one.constData()[i] - two.constData()[i]) < 1e-5f);
    }
    void orbitThroughVerticalAndRestart()
    {
        FixtureView view;
        view.resize(500, 500);
        const auto initial = view.frame()->worldToView;
        QTest::mousePress(&view, Qt::LeftButton, {}, {40, 20});
        QTest::mouseMove(&view, {40, 200});
        checkProjection(view);
        const auto vertical = view.frame()->worldToView;
        QVERIFY(qFuzzyCompare(std::abs(vertical.mapVector(QVector3D(0, 1, 0)).z()), 1.0f));
        QTest::mouseMove(&view, {40, 380});
        checkProjection(view);
        QVERIFY(view.frame()->worldToView != vertical);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {40, 380});

        // Reverse both moves starting from a different press position.
        QTest::mousePress(&view, Qt::LeftButton, {}, {300, 450});
        QTest::mouseMove(&view, {300, 90});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {300, 90});
        checkProjection(view);
        const auto restored = view.frame()->worldToView;
        for (int i = 0; i < 16; ++i)
            QVERIFY(std::abs(restored.constData()[i] - initial.constData()[i]) < 1e-5f);
    }
    void wheelDirectionAndLimits()
    {
        FixtureView view;
        const float initial = horizontalScale(view);
        scroll(view, {0, 120});
        QVERIFY(horizontalScale(view) > initial);
        scroll(view, {0, -120});
        QCOMPARE(horizontalScale(view), initial);
        scroll(view, {120, 0});
        scroll(view, {});
        QCOMPARE(horizontalScale(view), initial);
        scroll(view, {}, {0, -10});
        QVERIFY(horizontalScale(view) < initial);

        scroll(view, {0, 1000000});
        checkProjection(view);
        const float maximum = horizontalScale(view);
        QVERIFY(maximum > initial);
        scroll(view, {0, -120});
        QVERIFY(horizontalScale(view) < maximum);
        scroll(view, {0, -1000000});
        checkProjection(view);
        const float minimum = horizontalScale(view);
        QVERIFY(minimum < initial);
        scroll(view, {0, 120});
        QVERIFY(horizontalScale(view) > minimum);
    }
    void resizePreservesScale()
    {
        FixtureView view;
        view.resize(800, 400);
        scroll(view, {0, 240});
        checkProjection(view);
        const float scale = horizontalScale(view);
        view.resize(0, 400);
        QVERIFY(!view.frame());
        view.resize(400, 0);
        QVERIFY(!view.frame());
        view.resize(300, 700);
        checkProjection(view);
        QCOMPARE(horizontalScale(view), scale);
    }
};

QTEST_MAIN(GuiInputTest)
#include "gui-input-test.moc"
