// Created by GPT-6.3 Astra.
#include "space-view.h"
#include "emission.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {
constexpr int surfaceRadius = 128;

QImage litHemisphere(const QVector3D &light, const QColor &color)
{
    // Include a texel beyond the silhouette so filtering cannot sample the opposite edge.
    constexpr int size = 2 * (surfaceRadius + 1);
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    for (int row = 0; row < size; ++row) {
        auto *pixels = reinterpret_cast<QRgb *>(image.scanLine(row));
        const float y = (size / 2 - row - 0.5f) / surfaceRadius;
        for (int col = 0; col < size; ++col) {
            const float x = (col + 0.5f - size / 2) / surfaceRadius;
            // Orthographic projection of a unit sphere: its position is its outward normal.
            const float z = std::sqrt(std::max(0.0f, 1.0f - x * x - y * y));
            const float cosine = QVector3D::dotProduct({x, y, z}, light);
            // Soft diffuse illumination with a broad fill on the side facing away.
            constexpr float diffuse = 0.36f;
            const float shade = 1.0f - diffuse + diffuse * std::clamp(cosine, -1.0f, 1.0f);
            pixels[col] = qPremultiply(qRgba(qRound(color.red() * shade), qRound(color.green() * shade),
                                             qRound(color.blue() * shade), color.alpha()));
        }
    }
    return image;
}
} // namespace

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
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setPen(Qt::NoPen);

    // The concentric spheres share the light direction at the origin. Only orbit changes it.
    const auto toLight = scene->lightPositionWorld - scene->pointPositionWorld;
    const auto light = scene->worldToView.mapVector(toLight).normalized();
    if (shellSurface_.isNull() || shellLight_ != light) {
        QColor shell = turquoise;
        shell.setAlphaF(0.2);
        shellSurface_ = litHemisphere(light, shell);
        shellLight_ = light;
    }
    QBrush shellBrush(shellSurface_);

    const double farthestCorner = std::hypot(center.x(), center.y());
    const double zoom = std::exp2(log2Zoom_);
    const Shells shells{simulationFrame_};

    // Concentric shells fully cover smaller ones. After 28 outer layers the entire
    // remaining contribution is at most 255 * 0.8^28 < 0.5 per 8-bit channel.
    constexpr qint64 coveringLayers = 28;
    auto layers = std::min(shells.count(), coveringLayers);
    if (shells.count() > coveringLayers && shells.radius(coveringLayers - 1, zoom) < farthestCorner) {
        // Only visible rims need an extra pixel diagonal for partially covered antialiased pixels.
        const auto rimLayers = static_cast<qint64>(std::ceil(std::sqrt(2.0) / (framesPerSecond * zoom)));
        layers = std::min(shells.count(), coveringLayers + rimLayers);
    }
    for (qint64 emission = layers - 1; emission >= 0; --emission) {
        const double r = shells.radius(emission, zoom);
        if (r <= 0)
            continue;
        QTransform placement;
        placement.translate(center.x(), center.y());
        placement.scale(r / surfaceRadius, r / surfaceRadius);
        placement.translate(-shellSurface_.width() / 2, -shellSurface_.height() / 2);
        shellBrush.setTransform(placement);
        // The surface still covers the view when the rim is outside it. Avoid
        // sending unbounded ellipse coordinates to the raster paint engine.
        if (r >= farthestCorner) {
            painter.fillRect(QRect(QPoint(), viewport), shellBrush);
            continue;
        }
        painter.setBrush(shellBrush);
        painter.drawEllipse(center, r, r);
    }

    const QPointF focus = center + QPointF(light.x(), -light.y()) * (0.4 * radius);
    QRadialGradient surface(center, radius, focus);
    surface.setColorAt(0.5, turquoise);
    surface.setColorAt(1, turquoise.darker(165));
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
