// Created by GPT-6.3 Astra.
#include "space-view.h"

#include <QApplication>
#include <QTest>
#include <QWheelEvent>

#include <cmath>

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
} // namespace

class SpaceViewTest : public QObject
{
    Q_OBJECT

private slots:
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
