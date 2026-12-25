// Created by GPT-6.3 Astra.
#include "space-view.h"
#include "emission.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QTimer>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <limits>

class SourcePopup : public QWidget
{
public:
    explicit SourcePopup(SpaceView *view) : QWidget(view), view_(view)
    {
        setObjectName("source-popup");
        setFixedSize(256, 100);
        setStyleSheet("#source-popup { background:#171d2d; border:1px solid #38425a; border-radius:8px; }"
                      "QLabel { color:#f2f5fa; }"
                      "QLineEdit { background:#0b1120; color:#f2f5fa; border:1px solid #4b5873; border-radius:4px; padding:2px; }"
                      "QLineEdit:focus { border:1px solid #40e0d0; }"
                      "QLineEdit[invalid=\"true\"] { border:1px solid #e06c6c; }"
                      "QSlider::groove:horizontal { height:4px; background:#4b5873; border-radius:2px; }"
                      "QSlider::sub-page:horizontal { background:#40e0d0; border-radius:2px; }"
                      "QSlider::handle:horizontal { background:#40e0d0; width:14px; margin:-5px 0; border-radius:7px; }"
                      "QToolButton { color:white; border:0; border-radius:4px; font-size:18px; }"
                      "QToolButton:hover { background:rgba(255,255,255,25); }");
        auto *title = new QLabel(QString::fromUtf8("Forrás"), this);
        title->setGeometry(12, 12, 150, 24);
        auto *close = new QToolButton(this);
        close->setObjectName("source-close");
        close->setText(QString::fromUtf8("×"));
        close->setAccessibleName("Close");
        close->setCursor(Qt::PointingHandCursor);
        close->setGeometry(220, 12, 24, 24);
        connect(close, &QToolButton::clicked, this, &QWidget::hide);
        auto *label = new QLabel("AV", this);
        label->setGeometry(12, 44, 24, 28);
        slider_ = new QSlider(Qt::Horizontal, this);
        slider_->setObjectName("av-slider");
        slider_->setGeometry(44, 44, 128, 28);
        slider_->setRange(0, 100);
        field_ = new QLineEdit(this);
        field_->setObjectName("av-field");
        field_->setAlignment(Qt::AlignRight);
        field_->setGeometry(180, 44, 64, 28);
        field_->installEventFilter(this);
        auto *zero = new QLabel("0", this);
        zero->setGeometry(44, 74, 20, 18);
        auto *five = new QLabel("5", this);
        five->setAlignment(Qt::AlignRight);
        five->setGeometry(152, 74, 20, 18);
        connect(slider_, &QSlider::valueChanged, this, [this](int value) {
            view_->setAv(value / 20.0);
            sync();
        });
        connect(field_, &QLineEdit::returnPressed, this, [this] {
            const QString text = field_->text().trimmed();
            static const QRegularExpression decimal(QStringLiteral("^[+]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?$"));
            bool ok = false;
            const double value = text.toDouble(&ok);
            if (ok && decimal.match(text).hasMatch() && std::isfinite(value) && value >= 0)
                view_->setAv(value);
            else {
                field_->setProperty("invalid", true);
                field_->style()->unpolish(field_);
                field_->style()->polish(field_);
                QTimer::singleShot(600, field_, [this] {
                    field_->setProperty("invalid", false);
                    field_->style()->unpolish(field_);
                    field_->style()->polish(field_);
                });
            }
            sync();
        });
        hide();
    }

    void sync()
    {
        const QSignalBlocker blocker(slider_);
        slider_->setValue(qRound(std::min(view_->av(), 5.0) * 20));
        field_->setText(QLocale::c().toString(view_->av(), 'g', QLocale::FloatingPointShortest));
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == field_ && event->type() == QEvent::FocusOut)
            sync();
        if (watched == field_ && event->type() == QEvent::FocusIn)
            QTimer::singleShot(0, field_, &QLineEdit::selectAll);
        return QWidget::eventFilter(watched, event);
    }

private:
    SpaceView *view_;
    QSlider *slider_;
    QLineEdit *field_;
};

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

SpaceView::SpaceView(QWidget *parent) : QWidget(parent), popup_(new SourcePopup(this))
{
    setMouseTracking(true);
    qApp->installEventFilter(this);
}

void SpaceView::setPreviewCount(int count)
{
    previewCount_ = count >= 3 && count <= 5 ? count : 4;
    update();
}

void SpaceView::setAv(double value)
{
    if (!std::isfinite(value) || value < 0)
        return;
    av_ = value;
    update();
}

void SpaceView::setPhase(RunPhase phase)
{
    if (phase_ == phase)
        return;
    phase_ = phase;
    if (phase != RunPhase::Held)
        closeSourcePopup();
    update();
}

void SpaceView::closeSourcePopup()
{
    popup_->hide();
}

QPointF SpaceView::projectedPoint(const SpaceFrame &scene, const QVector3D &world) const
{
    const QVector3D ndc = (scene.projection * scene.worldToView).map(world);
    return QPointF((1.0 + ndc.x()) * width() / 2.0,
                   (1.0 - ndc.y()) * height() / 2.0);
}

QPointF SpaceView::sourcePosition() const
{
    const auto scene = frame();
    if (!scene)
        return QPointF(width() / 2.0, height() / 2.0);
    return projectedPoint(*scene, scene->pointPositionWorld);
}

bool SpaceView::sourceContains(const QPointF &position) const
{
    return QRectF(sourcePosition() - QPointF(12, 12), QSizeF(24, 24)).contains(position);
}

void SpaceView::clampPopup()
{
    const int maxX = std::max(8, width() - popup_->width() - 8);
    const int maxY = std::max(8, height() - popup_->height() - 8);
    const QPoint current(std::clamp(popup_->x(), 8, maxX), std::clamp(popup_->y(), 8, maxY));
    const QRect sourceObstacle(qRound(sourcePosition().x()) - 12,
                               qRound(sourcePosition().y()) - 12, 24, 24);
    const auto *controls = findChild<QWidget *>("run-controls");
    const QRect controlsObstacle = controls ? controls->geometry() : QRect();
    QList<QRect> obstacles{sourceObstacle};
    if (controls)
        obstacles.append(controlsObstacle);

    QList<int> xs{current.x(), 8, maxX};
    QList<int> ys{current.y(), 8, maxY};
    for (const QRect &obstacle : obstacles) {
        xs << std::clamp(obstacle.left() - popup_->width(), 8, maxX)
           << std::clamp(obstacle.right() + 1, 8, maxX);
        ys << std::clamp(obstacle.top() - popup_->height(), 8, maxY)
           << std::clamp(obstacle.bottom() + 1, 8, maxY);
    }
    QPoint best = current;
    qint64 bestDistance = std::numeric_limits<qint64>::max();
    QPoint controlsFallback = current;
    qint64 controlsFallbackDistance = std::numeric_limits<qint64>::max();
    for (int x : xs) {
        for (int y : ys) {
            const QRect candidate(QPoint(x, y), popup_->size());
            if (controls && candidate.intersects(controlsObstacle))
                continue;
            const qint64 dx = qint64(x) - current.x();
            const qint64 dy = qint64(y) - current.y();
            const qint64 distance = dx * dx + dy * dy;
            if (distance < controlsFallbackDistance) {
                controlsFallback = QPoint(x, y);
                controlsFallbackDistance = distance;
            }
            if (std::any_of(obstacles.cbegin(), obstacles.cend(),
                            [&](const QRect &obstacle) { return candidate.intersects(obstacle); }))
                continue;
            if (distance < bestDistance) {
                best = QPoint(x, y);
                bestDistance = distance;
            }
        }
    }
    // When the source and controls cannot both stay clear, keep the controls usable;
    // the moving source may pass behind the fixed popup.
    if (bestDistance == std::numeric_limits<qint64>::max() &&
        controlsFallbackDistance != std::numeric_limits<qint64>::max())
        best = controlsFallback;
    popup_->move(best);
}

void SpaceView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (popup_->isVisible())
        clampPopup();
}

bool SpaceView::eventFilter(QObject *watched, QEvent *event)
{
    auto *widget = qobject_cast<QWidget *>(watched);
    if (!popup_->isVisible() || !widget || (widget != this && !isAncestorOf(widget)))
        return QWidget::eventFilter(watched, event);
    if (event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        popup_->hide();
        return true;
    }
    if (event->type() == QEvent::MouseButtonPress) {
        const auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton && widget != popup_ && !popup_->isAncestorOf(widget)) {
            const QPoint position = mapFromGlobal(mouse->globalPosition().toPoint());
            const auto *controls = findChild<QWidget *>("run-controls");
            const bool onControls = controls && (widget == controls || controls->isAncestorOf(widget));
            if (onControls || !sourceContains(position))
                popup_->hide();
        }
    }
    return QWidget::eventFilter(watched, event);
}

std::optional<SpaceFrame> SpaceView::frame() const
{
    if (size().isEmpty())
        return std::nullopt;

    SpaceFrame scene;
    scene.worldToView.translate(0.0f, 0.0f, -10.0f);
    scene.worldToView.rotate(orientation_);

    const float pixelsPerUnit = 60.0f * std::exp2(log2Zoom_) / devicePixelRatioF();
    const float halfWidth = 0.5f * width() / pixelsPerUnit;
    const float halfHeight = 0.5f * height() / pixelsPerUnit;
    scene.projection.ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.0f, 20.0f);
    const auto geometry = simulationGeometry(simulationFrame_, av_);
    scene.pointPositionWorld = QVector3D(static_cast<float>(geometry.sourceX), 0.0f, 0.0f);
    return scene;
}

void SpaceView::setSimulationFrame(qint64 frame)
{
    simulationFrame_ = frame;
    update();
}

QList<PreviewCircle> SpaceView::previewCircles() const
{
    QList<PreviewCircle> circles;
    if (phase_ != RunPhase::Stopped || simulationFrame_ != 0)
        return circles;
    const auto scene = frame();
    if (!scene)
        return circles;
    const QVector3D xAxis = scene->worldToView.mapVector(QVector3D(1, 0, 0));
    const QPointF origin = projectedPoint(*scene, QVector3D(0, 0, 0));
    for (int i = 1; i <= previewCount_; ++i) {
        const double radius = 30.0 * i / previewCount_;
        const double offset = av_ * radius;
        const QPointF center = origin - QPointF(xAxis.x(), -xAxis.y()) * offset;
        circles.append({center, radius});
    }
    return circles;
}

void SpaceView::paintEvent(QPaintEvent *)
{
    const auto scene = frame();
    if (!scene)
        return;

    QPainter painter(this);
    painter.fillRect(rect(), scene->background);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setPen(Qt::NoPen);

    const QColor turquoise(64, 224, 208);
    const double scale = devicePixelRatioF();
    const auto geometry = simulationGeometry(simulationFrame_, av_);
    const double logicalPixelsPerWorld = 60.0 * std::exp2(log2Zoom_) / scale;

    if (shadingOrientation_ != orientation_ || shadingAv_ != av_) {
        shellShadings_.clear();
        shadingOrientation_ = orientation_;
        shadingAv_ = av_;
    }
    auto shadingFor = [&](const QVector3D &light) {
        for (const auto &entry : shellShadings_) {
            if (entry.light == light)
                return entry.image;
        }
        QColor shell = turquoise;
        shell.setAlphaF(0.2);
        const QImage image = litHemisphere(light, shell);
        shellShadings_.append({light, image});
        return image;
    };

    for (auto it = geometry.waves.crbegin(); it != geometry.waves.crend(); ++it) {
        const double r = it->radius * logicalPixelsPerWorld;
        if (r <= 0)
            continue;
        const QVector3D centerWorld(static_cast<float>(it->centerX), 0.0f, 0.0f);
        const QPointF center = projectedPoint(*scene, centerWorld);
        const double farthestCorner = std::hypot(
            std::max(center.x(), width() - center.x()),
            std::max(center.y(), height() - center.y()));
        const bool coversView = r >= farthestCorner;
        if (!coversView && !QRectF(center.x() - r, center.y() - r, 2 * r, 2 * r).intersects(rect()))
            continue;
        const QVector3D light = scene->worldToView.mapVector(scene->lightPositionWorld - centerWorld).normalized();
        const QImage shellSurface = shadingFor(light);
        QTransform placement;
        placement.translate(center.x(), center.y());
        placement.scale(r / surfaceRadius, r / surfaceRadius);
        placement.translate(-shellSurface.width() / 2.0, -shellSurface.height() / 2.0);
        QBrush shellBrush(shellSurface);
        shellBrush.setTransform(placement);
        if (coversView) {
            painter.fillRect(rect(), shellBrush);
            continue;
        }
        painter.setBrush(shellBrush);
        painter.drawEllipse(center, r, r);
    }

    if (phase_ == RunPhase::Stopped && simulationFrame_ == 0) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(64, 224, 208, 166), 1.0));
        for (const auto &circle : previewCircles())
            painter.drawEllipse(circle.center, circle.radius, circle.radius);
        painter.setPen(Qt::NoPen);
    }

    const QPointF projectedSource = projectedPoint(*scene, scene->pointPositionWorld);
    const QPointF source(qRound(projectedSource.x() * scale) / scale,
                         qRound(projectedSource.y() * scale) / scale);
    const double pointRadius = 3.0 / scale;
    const QVector3D toLight = scene->lightPositionWorld - scene->pointPositionWorld;
    const QVector3D light = scene->worldToView.mapVector(toLight).normalized();
    const QPointF focus = source + QPointF(light.x(), -light.y()) * (0.4 * pointRadius);
    QRadialGradient surface(source, pointRadius, focus);
    surface.setColorAt(0.5, turquoise);
    surface.setColorAt(1, turquoise.darker(165));
    painter.setBrush(surface);
    painter.drawEllipse(source, pointRadius, pointRadius);
    painter.end();
    emit framePainted();
}

void SpaceView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        dragPosition_ = event->position();
        pressPosition_ = event->position();
        sourceClick_ = sourceContains(event->position());
    } else
        QWidget::mousePressEvent(event);
}

void SpaceView::mouseMoveEvent(QMouseEvent *event)
{
    setCursor(sourceContains(event->position()) ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (!dragPosition_ || !(event->buttons() & Qt::LeftButton))
        return;

    if (sourceClick_) {
        if ((event->position() - pressPosition_).manhattanLength() < QApplication::startDragDistance())
            return;
        sourceClick_ = false;
    }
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
    if (event->button() == Qt::LeftButton) {
        if (sourceClick_ && sourceContains(event->position()) &&
            (event->position() - pressPosition_).manhattanLength() < QApplication::startDragDistance() &&
            !popup_->isVisible()) {
            popup_->sync();
            const auto center = sourcePosition();
            const int above = qRound(center.y()) - 24 - popup_->height();
            popup_->move(qRound(center.x()) - popup_->width() / 2,
                         above >= 8 ? above : qRound(center.y()) + 24);
            clampPopup();
            popup_->show();
            popup_->raise();
        }
        dragPosition_.reset();
        sourceClick_ = false;
    } else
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
