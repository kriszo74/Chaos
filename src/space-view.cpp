// Created by GPT-6.3 Astra.
#include "space-view.h"
#include "emission.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

std::optional<SpaceFrame> SpaceView::frame() const
{
    if (size().isEmpty())
        return std::nullopt;

    SpaceFrame scene;
    scene.worldToView.translate(0.0f, 0.0f, -10.0f);
    scene.worldToView.rotate(orientation_);

    const float pixelsPerUnit = 64.0f * std::exp2(log2Zoom_);
    const float halfWidth = 0.5f * width() / pixelsPerUnit;
    const float halfHeight = 0.5f * height() / pixelsPerUnit;
    scene.projection.ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.0f, 20.0f);
    return scene;
}

void SpaceView::setSimulationFrame(qint64 frame)
{
    simulationFrame_ = frame;
    update();
}

void SpaceView::paintEvent(QPaintEvent *)
{
    const auto scene = frame();
    if (!scene)
        return;

    QPainter painter(this);
    painter.fillRect(rect(), scene->background);

    // Project the sphere's center, then draw its silhouette in device pixels.
    const auto position = (scene->projection * scene->worldToView).map(scene->pointPositionWorld);
    const auto scale = devicePixelRatioF();
    const QSize viewport = size() * scale;
    const QPointF center(qRound((1 + position.x()) * viewport.width() / 2.0),
                         qRound((1 - position.y()) * viewport.height() / 2.0));
    painter.scale(1 / scale, 1 / scale);

    constexpr qreal radius = 3;
    const QColor turquoise(64, 224, 208);
    painter.setRenderHint(QPainter::Antialiasing);

    // Orthographic silhouettes, newest first. The rounded center makes the
    // top-left corner the farthest one; allow half a pixel for the stroke.
    const double limit = std::hypot(center.x(), center.y()) + 0.5;
    const double zoom = std::exp2(log2Zoom_);
    QColor outline = turquoise;
    outline.setAlphaF(0.2);
    painter.setPen(QPen(outline, 1));
    const Shells shells{simulationFrame_};
    for (qint64 emission = shells.count() - 1; emission >= 0; --emission) {
        const double r = shells.radius(emission, zoom);
        if (r > limit)
            break;
        if (r > 0)
            painter.drawEllipse(center, r, r);
    }

    const auto toLight = scene->lightPositionWorld - scene->pointPositionWorld;
    const auto light = scene->worldToView.mapVector(toLight).normalized();
    const QPointF focus = center + QPointF(light.x(), -light.y()) * (0.4 * radius);
    QRadialGradient surface(center, radius, focus);
    surface.setColorAt(0.5, turquoise);
    surface.setColorAt(1, turquoise.darker(165));
    painter.setPen(Qt::NoPen);
    painter.setBrush(surface);
    painter.drawEllipse(center, radius, radius);
    painter.end();
    emit framePainted();
}

void SpaceView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        dragPosition_ = event->position();
    else
        QWidget::mousePressEvent(event);
}

void SpaceView::mouseMoveEvent(QMouseEvent *event)
{
    if (!dragPosition_ || !(event->buttons() & Qt::LeftButton))
        return;

    const QPointF delta = event->position() - *dragPosition_;
    dragPosition_ = event->position();
    constexpr float degreesPerPixel = 0.5f;
    const QVector3D axis(delta.y(), delta.x(), 0.0f);
    const auto rotation = QQuaternion::fromAxisAndAngle(axis, axis.length() * degreesPerPixel);
    orientation_ = (rotation * orientation_).normalized();
    update();
}

void SpaceView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        dragPosition_.reset();
    else
        QWidget::mouseReleaseEvent(event);
}

void SpaceView::wheelEvent(QWheelEvent *event)
{
    const int angle = event->angleDelta().y();
    const int delta = angle != 0 ? angle : event->pixelDelta().y();
    if (delta == 0) {
        event->ignore();
        return;
    }

    constexpr double deltasPerDoubling = 8.0 * QWheelEvent::DefaultDeltasPerStep;
    log2Zoom_ = std::clamp(log2Zoom_ + delta / deltasPerDoubling, -12.0, 12.0);
    update();
}
