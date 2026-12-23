// Created by GPT-6.3 Astra.
#include "space-view.h"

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

void SpaceView::paintEvent(QPaintEvent *)
{
    const auto scene = frame();
    if (!scene)
        return;

    // The empty scene has no surfaces to illuminate.
    QPainter painter(this);
    painter.fillRect(rect(), scene->background);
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
