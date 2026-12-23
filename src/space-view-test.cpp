// Created by GPT-6.3 Astra.
#include "emission.h"
#include "space-view.h"

#include <QApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QWheelEvent>

#include <cmath>

using namespace std::chrono_literals;

namespace {
class ObservedView : public SpaceView
{
public:
    int paints = 0;

    void paintEvent(QPaintEvent *event) override
    {
        SpaceView::paintEvent(event);
        ++paints;
    }
};

void scroll(SpaceView &view, QPoint angle, QPoint pixels = {})
{
    const QPoint pos = view.rect().center();
    QWheelEvent event(pos, view.mapToGlobal(pos), pixels, angle, Qt::NoButton,
                      Qt::NoModifier, Qt::ScrollUpdate, false);
    QApplication::sendEvent(&view, &event);
}

float horizontalScale(const SpaceView &view)
{
    return view.frame()->projection.map(QVector3D(1, 0, -5)).x() * view.width() / 2;
}

void checkFixedPoint(SpaceView &view)
{
    const auto scene = view.frame();
    QVERIFY(scene);
    QCOMPARE(scene->pointPositionWorld, QVector3D(0, 0, 0));

    const QImage image = view.grab().toImage();
    const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
    QCOMPARE(image.pixelColor(center), QColor(64, 224, 208));

    // Measure the entire foreground in device pixels, including the antialiased edge.
    QRect bounds;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixel(x, y) != scene->background.rgb())
                bounds |= QRect(x, y, 1, 1);
        }
    }
    QCOMPARE(bounds, QRect(center - QPoint(3, 3), QSize(6, 6)));
    for (int y = -3; y < 3; ++y) {
        for (int x = -3; x < 3; ++x) {
            const auto color = image.pixelColor(center + QPoint(x, y));
            // Only the four corner pixels have centers outside the sphere.
            if (std::hypot(x + 0.5, y + 0.5) > 3)
                QVERIFY(color.green() < 32);
            else
                QVERIFY(color.green() > color.blue() && color.blue() > color.red());
        }
    }
}

void checkProjection(const SpaceView &view)
{
    const auto scene = view.frame();
    QVERIFY(scene);
    const auto transform = scene->projection * scene->worldToView;
    const auto center = transform.map(QVector3D());
    QVERIFY(std::abs(center.x()) < 1e-5f && std::abs(center.y()) < 1e-5f);
    QVERIFY(std::abs(center.z()) <= 1.0f);
    QVERIFY(qFuzzyCompare(float(scene->worldToView.determinant()), 1.0f));

    const float scale = horizontalScale(view);
    QVERIFY(std::isfinite(scale) && scale > 0);
    for (float depth : {-2.0f, -15.0f}) {
        const auto corner = scene->projection.map(QVector3D(1, 1, depth));
        QCOMPARE(corner.x() * view.width() / 2, scale);
        QCOMPARE(corner.y() * view.height() / 2, scale);
    }
}

void checkOutline(const QImage &image, int radius)
{
    const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
    const QColor background(3, 5, 12);
    const QColor turquoise(64, 224, 208);
    QCOMPARE(image.pixelColor(center), turquoise);
    for (QPoint direction : {QPoint(1, 0), QPoint(-1, 0), QPoint(0, 1), QPoint(0, -1)}) {
        const QPoint edge = center + direction * radius;
        const QPoint axis(std::abs(direction.x()), std::abs(direction.y()));
        QCOMPARE(image.pixelColor(edge - axis * 2), background);
        QCOMPARE(image.pixelColor(edge + axis), background);
        // The one-pixel antialiased stroke straddles the integer radius.
        const auto inside = image.pixelColor(edge - axis);
        const auto outside = image.pixelColor(edge);
        for (auto channel : {&QColor::red, &QColor::green, &QColor::blue}) {
            const int base = (background.*channel)();
            const double expected = ((turquoise.*channel)() - base) * 0.2;
            const int actual = (inside.*channel)() + (outside.*channel)() - 2 * base;
            QVERIFY(std::abs(actual - expected) <= 2);
        }
    }
}
} // namespace

class SpaceViewTest : public QObject
{
    Q_OBJECT

private slots:
    void emissionAges()
    {
        for (qint64 second = 0; second <= 12; ++second) {
            const Shells birth{second * 60};
            QCOMPARE(birth.count(), second + 1);
            QCOMPARE(birth.radius(second, 1), 0.0);
            const Shells later{birth.frame + 1};
            QCOMPARE(later.radius(second, 1), 1.0);
            for (qint64 i = 0; i < later.count(); ++i) {
                QCOMPARE(later.radius(i, 1), (second - i) * 60.0 + 1);
                QCOMPARE(later.radius(i, 2), 2 * later.radius(i, 1));
            }
        }
        QCOMPARE(Shells{599}.count(), 10);
        QCOMPARE(Shells{600}.count(), 11);
    }

    void frameDeadlines()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FrameSchedule schedule(mode);
            QCOMPARE(schedule.frame(), 0);
            for (qint64 frame = 1; frame <= 600; ++frame) {
                const std::chrono::nanoseconds deadline((frame * 1'000'000'000 + 59) / 60);
                QCOMPARE(schedule.nextDeadline(), deadline);
                schedule.advance(deadline - 1ns);
                QCOMPARE(schedule.frame(), frame - 1);
                schedule.advance(deadline);
                QCOMPARE(schedule.frame(), frame);
            }
            schedule.advance(12500ms);
            QCOMPARE(schedule.frame(), mode == FrameHandling::Drop ? 750 : 601);
            QCOMPARE(schedule.nextDeadline(), 12500ms + 16'666'667ns);
            schedule.advance(12501ms);
            QCOMPARE(schedule.frame(), mode == FrameHandling::Drop ? 750 : 601);
        }
    }

    void configuration()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile config(directory.filePath("config.toml"));
        QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Drop);
        for (const auto text : {"", "# no setting\n", "frame_handling = \"drop\"",
                                "frame_handling = \"unknown\"", "frame_handling = slowdown",
                                "frame_handling = \"slowdown\" trailing",
                                "frame_handling = \"slowdown\"\nframe_handling = \"slowdown\""}) {
            QVERIFY(config.open(QIODevice::WriteOnly));
            QCOMPARE(config.write(text), qstrlen(text));
            config.close();
            QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Drop);
        }
        for (const auto text : {"# mode\n  frame_handling = \"slowdown\" # keep every frame\n",
                                "\"frame_handling\" = \"slowdown\"", "'frame_handling' = \"slowdown\""}) {
            QVERIFY(config.open(QIODevice::WriteOnly));
            QCOMPARE(config.write(text), qstrlen(text));
            config.close();
            QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Slowdown);
        }
    }

    void delayedRendering()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile config(directory.filePath("config.toml"));
        QVERIFY(config.open(QIODevice::WriteOnly));
        QVERIFY(config.write("frame_handling = \"slowdown\"") > 0);
        config.close();

        for (auto mode : {FrameHandling::Slowdown, FrameHandling::Drop}) {
            QList<qint64> painted;
            QList<qint64> expected;
            QElapsedTimer elapsed;
            const auto wallFrame = [&] { return elapsed.nsecsElapsed() * 60 / 1'000'000'000; };
            SpaceView view;
            view.resize(320, 240);
            const auto handling = readFrameHandling(config.fileName());
            elapsed.start();
            EmissionClock clock(view, handling);
            if (mode == FrameHandling::Slowdown) {
                // This edit only takes effect when the next clock starts.
                QVERIFY(config.open(QIODevice::WriteOnly));
                QVERIFY(config.write("frame_handling = \"drop\"") > 0);
                config.close();
                QTest::qWait(60);
                QCOMPARE(view.simulationFrame(), 0);
            }
            connect(&view, &SpaceView::framePainted, &view, [&] {
                if (painted.size() >= 4 || (!painted.isEmpty() && painted.last() == view.simulationFrame()))
                    return;
                painted.append(view.simulationFrame());
                expected.append(wallFrame());
                QTest::qSleep(55);
            });
            view.show();
            QTRY_COMPARE(painted.size(), 4);
            if (mode == FrameHandling::Slowdown) {
                QCOMPARE(painted, QList<qint64>({0, 1, 2, 3}));
                // Even with the event loop running, a pending frame must not be overwritten.
                view.repaint();
                view.setUpdatesEnabled(false);
                const auto pending = view.simulationFrame() + 1;
                QTRY_COMPARE(view.simulationFrame(), pending);
                QTest::qWait(60);
                QCOMPARE(view.simulationFrame(), pending);
                view.setUpdatesEnabled(true);
            } else {
                // Allow two frames of scheduling jitter, regardless of paint throughput.
                for (int i = 1; i < painted.size(); ++i) {
                    QVERIFY(painted[i] - painted[i - 1] >= 3);
                    QCOMPARE_LE(std::abs(painted[i] - expected[i]), 2);
                }
                // The artificial delay ends after the fourth paint.
                QTest::qWait(200);
                QCOMPARE_LE(std::abs(view.simulationFrame() - wallFrame()), 2);
            }
            const auto frame = view.simulationFrame();
            scroll(view, {0, 960});
            view.repaint();
            view.repaint();
            QCOMPARE(view.simulationFrame(), frame);
        }
    }

    void projectedShells()
    {
        SpaceView view;
        view.resize(400, 320);
        const auto initial = view.grab().toImage();
        view.setSimulationFrame(1);
        QCOMPARE(view.grab().toImage(), initial);
        view.setSimulationFrame(75);
        const auto before = view.grab().toImage();
        checkOutline(before, 15);
        checkOutline(before, 75);
        scroll(view, {0, 960});
        const auto zoomed = view.grab().toImage();
        checkOutline(zoomed, 30);
        checkOutline(zoomed, 150);
        view.setSimulationFrame(76);
        const auto next = view.grab().toImage();
        checkOutline(next, 32);
        checkOutline(next, 152);
        QTest::mousePress(&view, Qt::LeftButton, {}, {200, 160});
        QTest::mouseMove(&view, {320, 160});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {320, 160});
        const auto rotated = view.grab().toImage();
        QVERIFY(rotated != next);
        checkOutline(rotated, 32);
        checkOutline(rotated, 152);
    }

    void shellsReturnAtCurrentAge()
    {
        SpaceView view;
        // Keep the half-diagonal near 200 physical pixels at every device scale.
        view.resize(QSize(320, 240) / view.devicePixelRatioF());
        // A shell beyond both half-extents is still visible near the corners.
        const int radius = 180;
        view.setSimulationFrame(radius);
        const auto first = view.grab().toImage();
        const QPoint corner(qRound(first.width() / 2.0) + radius * 4 / 5,
                            qRound(first.height() / 2.0) - radius * 3 / 5);
        QVERIFY(first.pixelColor(corner) != view.frame()->background);
        view.setSimulationFrame(600);
        const auto atTen = view.grab().toImage();
        checkOutline(atTen, 60);
        view.setSimulationFrame(720);
        QCOMPARE(view.grab().toImage(), atTen);
        scroll(view, {0, -2880});
        const auto zoomedOut = view.grab().toImage();
        checkOutline(zoomedOut, 90);
        checkOutline(zoomedOut, 75);
        QCOMPARE(zoomedOut.pixelColor(zoomedOut.width() / 2 + 97, zoomedOut.height() / 2),
                 view.frame()->background);
        scroll(view, {0, 2880});
        view.setSimulationFrame(60LL * 1'000'000'000 + 15);
        const auto muchLater = view.grab().toImage();
        checkOutline(muchLater, 15);
        checkOutline(muchLater, 75);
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
        SpaceView view;
        view.resize(320, 240);
        for (int delta : {0, 960, -1920, 1000000, -1000000}) {
            scroll(view, {0, delta});
            checkFixedPoint(view);
        }
        view.resize(241, 321);
        checkFixedPoint(view);
    }

    void diagonalOrbitIgnoresEventCoalescing()
    {
        SpaceView single, split;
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
        SpaceView view;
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
        SpaceView view;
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
        SpaceView view;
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

QTEST_MAIN(SpaceViewTest)
#include "space-view-test.moc"
