// S0 baseline input-event trace capture (DeepSeek V4.1 Flash 1214, opencode-go/deepseek-v4.1-flash).
// Temporary baseline evidence harness; not part of the product build.
#include "emission.h"
#include "run-controls.h"
#include "space-view.h"

#include <QAbstractButton>
#include <QApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QTest>
#include <QToolButton>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {

double rounded(double value)
{
    return QString::number(value, 'g', 15).toDouble();
}

QJsonArray vec3(const QVector3D &v)
{
    return QJsonArray{rounded(v.x()), rounded(v.y()), rounded(v.z())};
}

QJsonObject viewState(SpaceView &view)
{
    QJsonObject o;
    o["size"] = QJsonArray{view.width(), view.height()};
    const char *phase = "Stopped";
    if (view.phase() == RunPhase::Running)
        phase = "Running";
    else if (view.phase() == RunPhase::Paused)
        phase = "Paused";
    else if (view.phase() == RunPhase::Held)
        phase = "Held";
    o["phase"] = QString::fromLatin1(phase);
    o["simulation_frame"] = static_cast<qint64>(view.simulationFrame());
    o["av"] = rounded(view.av());
    o["resolution"] = view.resolution();
    o["alternating"] = view.alternatingEnabled();
    o["complementary"] = view.complementaryDisplayEnabled();
    o["chosen_color_index"] = view.chosenColorIndex();
    o["device_pixel_ratio"] = rounded(view.devicePixelRatioF());
    o["drag_distance"] = QApplication::startDragDistance();
    const QColor jp = view.jelenpontColor();
    o["jelenpont_color"] = jp.name(QColor::HexRgb);
    auto *sourcePopup = view.findChild<QWidget *>(QStringLiteral("source-popup"));
    auto *resolutionPopup = view.findChild<QWidget *>(QStringLiteral("resolution-popup"));
    if (sourcePopup) {
        QJsonObject p;
        p["visible"] = sourcePopup->isVisible();
        const QRect g = sourcePopup->geometry();
        p["geometry"] = QJsonArray{g.x(), g.y(), g.width(), g.height()};
        o["source_popup"] = p;
    }
    if (resolutionPopup) {
        QJsonObject p;
        p["visible"] = resolutionPopup->isVisible();
        const QRect g = resolutionPopup->geometry();
        p["geometry"] = QJsonArray{g.x(), g.y(), g.width(), g.height()};
        o["resolution_popup"] = p;
    }
    const auto scene = view.frame();
    o["frame_available"] = scene.has_value();
    if (!scene) {
        o["preview_count"] = view.previewCircles().size();
        return o;
    }
    o["origin_view"] = vec3(scene->worldToView.map(QVector3D()));
    o["eye"] = vec3(scene->worldToView.inverted().map(QVector3D()));
    o["axis_x"] = vec3(scene->worldToView.mapVector(QVector3D(1, 0, 0)));
    o["axis_y"] = vec3(scene->worldToView.mapVector(QVector3D(0, 1, 0)));
    o["axis_z"] = vec3(scene->worldToView.mapVector(QVector3D(0, 0, 1)));
    o["horizontal_scale"] = rounded(scene->projection.map(QVector3D(1, 0, -5)).x() * view.width() / 2.0);
    o["vertical_scale"] = rounded(scene->projection.map(QVector3D(0, 1, -5)).y() * view.height() / 2.0);
    const QVector3D point = scene->pointPositionWorld;
    o["source_world_x"] = rounded(point.x());
    const QVector3D ndc = (scene->projection * scene->worldToView).map(point);
    o["source_projected"] = QJsonArray{rounded((1.0 + ndc.x()) * view.width() / 2.0),
                                        rounded((1.0 - ndc.y()) * view.height() / 2.0)};
    o["preview_count"] = view.previewCircles().size();
    return o;
}

void scroll(SpaceView &view, QPoint angle, QPoint pixels = {})
{
    const QPoint pos = view.rect().center();
    QWheelEvent event(pos, view.mapToGlobal(pos), pixels, angle, Qt::NoButton,
                      Qt::NoModifier, Qt::ScrollUpdate, false);
    QApplication::sendEvent(&view, &event);
}

void showView(SpaceView &view, int width, int height)
{
    view.resize(width, height);
    view.show();
    QTest::qWaitForWindowExposed(&view);
    QApplication::processEvents();
}

QJsonObject cameraBackgroundDrag()
{
    SpaceView view;
    view.resize(400, 400);
    QJsonObject t;
    t["initial"] = viewState(view);
    QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, QPoint(40, 20));
    t["after_press"] = viewState(view);
    QTest::mouseMove(&view, QPoint(40, 200));
    t["after_move_1"] = viewState(view);
    QTest::mouseMove(&view, QPoint(40, 380));
    t["after_move_2"] = viewState(view);
    QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, QPoint(40, 380));
    t["after_release"] = viewState(view);
    return t;
}

QJsonObject cameraDiagonalSplit()
{
    SpaceView single;
    single.resize(400, 400);
    QTest::mousePress(&single, Qt::LeftButton, Qt::NoModifier, QPoint(10, 10));
    QTest::mouseMove(&single, QPoint(370, 370));
    QTest::mouseRelease(&single, Qt::LeftButton, Qt::NoModifier, QPoint(370, 370));

    SpaceView split;
    split.resize(400, 400);
    QTest::mousePress(&split, Qt::LeftButton, Qt::NoModifier, QPoint(10, 10));
    QTest::mouseMove(&split, QPoint(190, 190));
    QTest::mouseMove(&split, QPoint(370, 370));
    QTest::mouseRelease(&split, Qt::LeftButton, Qt::NoModifier, QPoint(370, 370));

    QJsonObject t;
    t["single"] = viewState(single);
    t["split"] = viewState(split);
    return t;
}

QJsonObject cameraVerticalReversal()
{
    SpaceView view;
    view.resize(500, 500);
    QJsonObject t;
    t["initial"] = viewState(view);
    QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, QPoint(40, 20));
    QTest::mouseMove(&view, QPoint(40, 200));
    t["vertical_move"] = viewState(view);
    QTest::mouseMove(&view, QPoint(40, 380));
    t["crossing_move"] = viewState(view);
    QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, QPoint(40, 380));
    QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, QPoint(300, 450));
    QTest::mouseMove(&view, QPoint(300, 90));
    t["reversal_move"] = viewState(view);
    QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, QPoint(300, 90));
    t["restored"] = viewState(view);
    return t;
}

QJsonObject wheelZoom()
{
    SpaceView view;
    view.resize(500, 400);
    QJsonObject t;
    t["initial"] = viewState(view);
    scroll(view, QPoint(0, 120));
    t["angle_plus_120"] = viewState(view);
    scroll(view, QPoint(0, -120));
    t["angle_minus_120"] = viewState(view);
    scroll(view, QPoint(120, 0));
    t["horizontal_angle_120"] = viewState(view);
    scroll(view, QPoint(0, 0), QPoint(0, 0));
    t["zero_delta"] = viewState(view);
    scroll(view, QPoint(0, 0), QPoint(0, -10));
    t["pixel_minus_10"] = viewState(view);
    scroll(view, QPoint(0, 1000000));
    t["max_zoom"] = viewState(view);
    scroll(view, QPoint(0, -120));
    t["after_max_back_120"] = viewState(view);
    scroll(view, QPoint(0, -1000000));
    t["min_zoom"] = viewState(view);
    scroll(view, QPoint(0, 120));
    t["after_min_forward_120"] = viewState(view);
    return t;
}

QJsonObject resizeZero()
{
    SpaceView view;
    view.resize(800, 400);
    scroll(view, QPoint(0, 240));
    QJsonObject t;
    t["zoomed"] = viewState(view);
    view.resize(0, 400);
    t["zero_width"] = viewState(view);
    view.resize(400, 0);
    t["zero_height"] = viewState(view);
    view.resize(300, 700);
    t["restored"] = viewState(view);
    return t;
}

QJsonObject sourceClickAndBounds()
{
    SpaceView view;
    showView(view, 960, 640);
    QJsonObject t;
    t["initial"] = viewState(view);
    const auto state = viewState(view);
    const QJsonArray projected = state["source_projected"].toArray();
    const QPoint center(qRound(projected[0].toDouble()), qRound(projected[1].toDouble()));
    t["source_center"] = QJsonArray{center.x(), center.y()};
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center);
    t["click_center"] = viewState(view);
    view.closeSourcePopup();
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(11, 0));
    t["click_plus_11"] = viewState(view);
    view.closeSourcePopup();
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(12, 0));
    t["click_plus_12"] = viewState(view);
    view.closeSourcePopup();
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(-12, 0));
    t["click_minus_12"] = viewState(view);
    view.closeSourcePopup();
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(13, 0));
    t["click_plus_13"] = viewState(view);
    view.closeSourcePopup();
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(-13, 0));
    t["click_minus_13"] = viewState(view);
    view.closeSourcePopup();
    return t;
}

QJsonObject sourceDragThreshold()
{
    QJsonObject t;
    const int threshold = QApplication::startDragDistance();
    t["start_drag_distance"] = threshold;
    {
        SpaceView view;
        showView(view, 960, 640);
        const auto initial = viewState(view);
        const QJsonArray projected = initial["source_projected"].toArray();
        const QPoint center(qRound(projected[0].toDouble()), qRound(projected[1].toDouble()));
        QJsonObject row;
        row["initial"] = initial;
        QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, center);
        QTest::mouseMove(&view, center + QPoint(threshold - 1, 0));
        row["after_below_threshold_move"] = viewState(view);
        QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(threshold - 1, 0));
        row["after_release"] = viewState(view);
        t["below_threshold"] = row;
    }
    {
        SpaceView view;
        showView(view, 960, 640);
        const auto initial = viewState(view);
        const QJsonArray projected = initial["source_projected"].toArray();
        const QPoint center(qRound(projected[0].toDouble()), qRound(projected[1].toDouble()));
        QJsonObject row;
        row["initial"] = initial;
        QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, center);
        QTest::mouseMove(&view, center + QPoint(threshold, 0));
        row["after_threshold_move"] = viewState(view);
        QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(threshold, 0));
        row["after_release"] = viewState(view);
        t["at_threshold"] = row;
    }
    {
        SpaceView view;
        showView(view, 960, 640);
        const auto initial = viewState(view);
        const QJsonArray projected = initial["source_projected"].toArray();
        const QPoint center(qRound(projected[0].toDouble()), qRound(projected[1].toDouble()));
        QJsonObject row;
        row["initial"] = initial;
        QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, center);
        QTest::mouseMove(&view, center + QPoint(threshold + 20, 0));
        row["after_beyond_move"] = viewState(view);
        QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, center + QPoint(threshold + 20, 0));
        row["after_release"] = viewState(view);
        t["beyond_threshold"] = row;
    }
    return t;
}

QJsonObject rightClick()
{
    SpaceView view;
    EmissionClock clock(view, FrameHandling::Drop);
    RunControls runControls(view, clock);
    showView(view, 960, 640);
    QJsonObject t;
    t["initial"] = viewState(view);
    QTest::mouseClick(&view, Qt::RightButton, Qt::NoModifier, QPoint(100, 100));
    t["scene_right_click"] = viewState(view);
    view.closeResolutionPopup();
    const QJsonArray projected = t["initial"].toObject()["source_projected"].toArray();
    const QPoint center(qRound(projected[0].toDouble()), qRound(projected[1].toDouble()));
    QTest::mouseClick(&view, Qt::RightButton, Qt::NoModifier, center);
    t["source_right_click"] = viewState(view);
    view.closeResolutionPopup();
    auto *controls = view.findChild<QWidget *>(QStringLiteral("run-controls"));
    if (controls) {
        const QPoint controlCenter = controls->geometry().center();
        QTest::mouseClick(&view, Qt::RightButton, Qt::NoModifier, controlCenter);
        t["control_bar_right_click"] = viewState(view);
    }
    return t;
}

QJsonObject avCommit()
{
    SpaceView view;
    showView(view, 960, 640);
    QJsonObject t;
    const auto initial = viewState(view);
    const QJsonArray projected = initial["source_projected"].toArray();
    const QPoint center(qRound(projected[0].toDouble()), qRound(projected[1].toDouble()));
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center);
    auto *field = view.findChild<QLineEdit *>(QStringLiteral("av-field"));
    t["popup_opened"] = viewState(view);
    t["field_initial_text"] = field ? field->text() : QString();
    if (field) {
        field->setFocus();
        field->selectAll();
        QTest::keyClicks(field, QStringLiteral("7.25"));
        QTest::keyClick(field, Qt::Key_Return);
        t["after_valid_commit"] = viewState(view);
        t["field_valid_text"] = field->text();
        field->selectAll();
        QTest::keyClicks(field, QStringLiteral("-1"));
        QTest::keyClick(field, Qt::Key_Return);
        t["after_negative_commit"] = viewState(view);
        t["field_negative_text"] = field->text();
        field->selectAll();
        QTest::keyClicks(field, QStringLiteral("nan"));
        QTest::keyClick(field, Qt::Key_Return);
        t["after_nan_commit"] = viewState(view);
        t["field_nan_text"] = field->text();
        field->selectAll();
        QTest::keyClicks(field, QStringLiteral("0.53"));
        QTest::keyClick(field, Qt::Key_Return);
        t["after_decimal_commit"] = viewState(view);
        t["field_decimal_text"] = field->text();
    }
    return t;
}

QJsonObject resolutionSelect()
{
    SpaceView view;
    showView(view, 960, 640);
    QJsonObject t;
    QTest::mouseClick(&view, Qt::RightButton, Qt::NoModifier, QPoint(300, 200));
    t["opened"] = viewState(view);
    auto *segment = view.findChild<QAbstractButton *>(QStringLiteral("resolution-5"));
    if (segment) {
        QTest::mouseClick(segment, Qt::LeftButton);
        t["after_click_5"] = viewState(view);
        auto *current = view.findChild<QLabel *>(QStringLiteral("resolution-current"));
        t["current_text"] = current ? current->text() : QString();
    }
    QTest::keyClick(&view, Qt::Key_Escape);
    t["after_escape"] = viewState(view);
    return t;
}

QJsonObject runControlTransitions()
{
    SpaceView view;
    showView(view, 960, 640);
    EmissionClock clock(view, FrameHandling::Drop);
    QObject::connect(&clock, &EmissionClock::phaseChanged, &view, &SpaceView::setPhase);
    RunControls controls(view, clock);
    auto *play = view.findChild<QToolButton *>(QStringLiteral("play"));
    auto *stop = view.findChild<QToolButton *>(QStringLiteral("stop"));
    QJsonObject t;
    auto record = [&](const QString &key) {
        QJsonObject s = viewState(view);
        const char *phase = "Stopped";
        if (clock.phase() == RunPhase::Running)
            phase = "Running";
        else if (clock.phase() == RunPhase::Paused)
            phase = "Paused";
        else if (clock.phase() == RunPhase::Held)
            phase = "Held";
        s["clock_phase"] = QString::fromLatin1(phase);
        t[key] = s;
    };
    record("initial");
    if (play) {
        QTest::mouseClick(play, Qt::LeftButton);
        record("after_play");
        QTest::mouseClick(play, Qt::LeftButton);
        record("after_pause");
        QTest::mouseClick(play, Qt::LeftButton);
        record("after_resume");
    }
    if (stop) {
        QTest::mouseClick(stop, Qt::LeftButton);
        record("after_stop");
    }
    clock.stop();
    return t;
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QJsonObject root;
    root["schema"] = QStringLiteral("chaos-s0-actual-input-traces-v1");
    root["platform"] = QGuiApplication::platformName();
    root["traces"] = QJsonObject{
        {QStringLiteral("camera_background_drag"), cameraBackgroundDrag()},
        {QStringLiteral("camera_diagonal_split"), cameraDiagonalSplit()},
        {QStringLiteral("camera_vertical_reversal"), cameraVerticalReversal()},
        {QStringLiteral("wheel_zoom"), wheelZoom()},
        {QStringLiteral("resize_zero"), resizeZero()},
        {QStringLiteral("source_click_and_bounds"), sourceClickAndBounds()},
        {QStringLiteral("source_drag_threshold"), sourceDragThreshold()},
        {QStringLiteral("right_click"), rightClick()},
        {QStringLiteral("av_commit"), avCommit()},
        {QStringLiteral("resolution_select"), resolutionSelect()},
        {QStringLiteral("run_control_transitions"), runControlTransitions()},
    };
    const QString path = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString();
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QFile stdoutFile;
        stdoutFile.open(stdout, QIODevice::WriteOnly);
        stdoutFile.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        return 1;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return 0;
}
