// Created by GPT-6.3 Astra.
#include "space-view.h"
#include "colors.h"
#include "emission.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <QAbstractButton>
#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QApplication>
#include <QEnterEvent>
#include <QFocusEvent>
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
#include <array>
#include <cmath>
#include <limits>

namespace {
class PaletteSwatch : public QAbstractButton
{
public:
    explicit PaletteSwatch(int index, const QColor &color, QWidget *parent)
        : QAbstractButton(parent), index_(index), color_(color)
    {
        setObjectName(QStringLiteral("color-swatch-%1").arg(index));
        setCheckable(true);
        setAutoExclusive(true);
        setFixedSize(28, 28);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(index == Colors::defaultIndex ? Qt::StrongFocus : Qt::ClickFocus);
    }

    int paletteIndex() const { return index_; }
    bool keyboardFocusVisible() const { return keyboardFocusVisible_; }
    void setKeyboardFocusVisible(bool visible)
    {
        if (keyboardFocusVisible_ == visible)
            return;
        keyboardFocusVisible_ = visible;
        if (QWidget *parent = parentWidget()) {
            parent->update();
            if (QWidget *grandparent = parent->parentWidget())
                grandparent->update();
        }
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color_);
        painter.drawRoundedRect(QRectF(rect()), 4, 4);

        if (isChecked() || hovered_) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(Qt::white, 1));
            painter.drawRoundedRect(QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), 3, 3);
        }

        if (isChecked()) {
            const QPointF center(width() / 2.0, height() / 2.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(3, 5, 12));
            painter.drawEllipse(center, 7.0, 7.0);

            QPainterPath check;
            check.moveTo(center.x() - 3.5, center.y() + 0.5);
            check.lineTo(center.x() - 1.0, center.y() + 3.0);
            check.lineTo(center.x() + 3.5, center.y() - 2.5);
            painter.setPen(QPen(Qt::white, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(check);
        }
    }

    void enterEvent(QEnterEvent *event) override
    {
        hovered_ = true;
        update();
        QAbstractButton::enterEvent(event);
    }

    void leaveEvent(QEvent *event) override
    {
        hovered_ = false;
        update();
        QAbstractButton::leaveEvent(event);
    }

    void focusInEvent(QFocusEvent *event) override
    {
        if (event->reason() == Qt::MouseFocusReason)
            setKeyboardFocusVisible(false);
        else if (event->reason() != Qt::ActiveWindowFocusReason)
            setKeyboardFocusVisible(true);
        QAbstractButton::focusInEvent(event);
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        if (event->reason() != Qt::ActiveWindowFocusReason)
            setKeyboardFocusVisible(false);
        QAbstractButton::focusOutEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            setKeyboardFocusVisible(false);
            setFocus(Qt::MouseFocusReason);
        }
        QAbstractButton::mousePressEvent(event);
    }

private:
    int index_;
    QColor color_;
    bool hovered_ = false;
    bool keyboardFocusVisible_ = false;
};

} // namespace

class SourcePopup : public QWidget
{
public:
    explicit SourcePopup(SpaceView *view) : QWidget(view), view_(view)
    {
        setObjectName("source-popup");
        setFixedSize(244, 184);
        setStyleSheet("#source-popup { background:#171d2d; border:1px solid #38425a; border-radius:8px; }"
                      "QLabel { color:#f2f5fa; }"
                      "QLabel#source-color-label { font-size:12px; font-weight:600; }"
                      "QLabel#source-endpoint { color:#aab3c5; font-size:12px; }"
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
        close->setFocusPolicy(Qt::StrongFocus);
        close->setGeometry(208, 12, 24, 24);
        connect(close, &QToolButton::clicked, this, &QWidget::hide);

        auto *colorLabel = new QLabel(QString::fromUtf8("Szín"), this);
        colorLabel->setObjectName("source-color-label");
        colorLabel->setGeometry(12, 44, 60, 16);
        colorLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        paletteGroup_ = new QWidget(this);
        paletteGroup_->setObjectName("color-palette");
        paletteGroup_->setGeometry(44, 64, 156, 60);
        paletteGroup_->setFocusPolicy(Qt::NoFocus);
        paletteGroup_->setAccessibleName(QStringLiteral("Color"));

        for (int index = 0; index < Colors::paletteSize; ++index) {
            const auto &entry = Colors::palette()[static_cast<std::size_t>(index)];
            auto *swatch = new PaletteSwatch(index, entry.color, paletteGroup_);
            swatch->setAccessibleName(entry.name);
            swatch->setAccessibleDescription(
                QStringLiteral("Paired complementary: %1")
                    .arg(Colors::palette()[static_cast<std::size_t>((index + Colors::paletteSize / 2) % Colors::paletteSize)].name));
            swatch->setGeometry((index % 5) * 32, (index / 5) * 32, 28, 28);
            swatch->installEventFilter(this);
            connect(swatch, &QAbstractButton::clicked, this, [this, index] { selectColor(index, false); });
            swatches_[static_cast<std::size_t>(index)] = swatch;
        }

        auto *label = new QLabel("AV", this);
        label->setGeometry(12, 128, 18, 28);
        slider_ = new QSlider(Qt::Horizontal, this);
        slider_->setObjectName("av-slider");
        slider_->setGeometry(38, 128, 122, 28);
        slider_->setRange(0, 100);
        slider_->setFocusPolicy(Qt::StrongFocus);
        field_ = new QLineEdit(this);
        field_->setObjectName("av-field");
        field_->setAlignment(Qt::AlignRight);
        field_->setGeometry(168, 128, 64, 28);
        field_->setFocusPolicy(Qt::StrongFocus);
        field_->installEventFilter(this);
        auto *zero = new QLabel("0", this);
        zero->setObjectName("source-endpoint");
        zero->setGeometry(38, 160, 20, 12);
        auto *five = new QLabel("5", this);
        five->setObjectName("source-endpoint");
        five->setAlignment(Qt::AlignRight);
        five->setGeometry(140, 160, 20, 12);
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
        sync();
        hide();
    }

    void sync()
    {
        const QSignalBlocker blocker(slider_);
        slider_->setValue(qRound(std::min(view_->av(), 5.0) * 20));
        field_->setText(QLocale::c().toString(view_->av(), 'g', QLocale::FloatingPointShortest));

        const int chosenIndex = view_->chosenColorIndex();
        for (int index = 0; index < Colors::paletteSize; ++index) {
            auto *swatch = swatches_[static_cast<std::size_t>(index)];
            swatch->setChecked(index == chosenIndex);
            swatch->setFocusPolicy(index == chosenIndex ? Qt::StrongFocus : Qt::ClickFocus);
        }
        paletteGroup_->setAccessibleDescription(
            QStringLiteral("Current color pair: %1 and %2")
                .arg(Colors::chosenName(chosenIndex), Colors::complementaryName(chosenIndex)));
        update();
    }

    void announceColorPair() const
    {
        const int chosenIndex = view_->chosenColorIndex();
        QAccessibleAnnouncementEvent event(
            paletteGroup_, QStringLiteral("Current color pair: %1 and %2")
                               .arg(Colors::chosenName(chosenIndex), Colors::complementaryName(chosenIndex)));
        QAccessible::updateAccessibility(&event);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == field_ && event->type() == QEvent::FocusOut)
            sync();
        if (watched == field_ && event->type() == QEvent::FocusIn)
            QTimer::singleShot(0, field_, &QLineEdit::selectAll);

        auto *swatch = dynamic_cast<PaletteSwatch *>(watched);
        if (swatch && event->type() == QEvent::KeyPress) {
            const auto *key = static_cast<QKeyEvent *>(event);
            const int index = swatch->paletteIndex();
            const int row = index / 5;
            const int column = index % 5;
            int target = index;
            switch (key->key()) {
            case Qt::Key_Left:
                target = row * 5 + (column + 4) % 5;
                break;
            case Qt::Key_Right:
                target = row * 5 + (column + 1) % 5;
                break;
            case Qt::Key_Up:
            case Qt::Key_Down:
                target = (index + Colors::paletteSize / 2) % Colors::paletteSize;
                break;
            case Qt::Key_Home:
                target = row * 5;
                break;
            case Qt::Key_End:
                target = row * 5 + 4;
                break;
            case Qt::Key_Space:
            case Qt::Key_Return:
            case Qt::Key_Enter:
                swatch->setKeyboardFocusVisible(true);
                selectColor(index, false);
                return true;
            default:
                return QWidget::eventFilter(watched, event);
            }
            if (target == index)
                swatch->setKeyboardFocusVisible(true);
            selectColor(target, true, Qt::OtherFocusReason);
            return true;
        }
        return QWidget::eventFilter(watched, event);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        event->accept();
    }

    void paintEvent(QPaintEvent *event) override
    {
        QWidget::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const QPen outline(QColor(0x38, 0x42, 0x5A), 1);
        painter.setPen(outline);
        painter.setBrush(view_->chosenColor());
        painter.drawRoundedRect(QRectF(202.5, 45.5, 13, 13), 3, 3);
        painter.setBrush(view_->complementaryColor());
        painter.drawRoundedRect(QRectF(218.5, 45.5, 13, 13), 3, 3);

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(0x40, 0xE0, 0xD0), 2));
        for (auto *swatch : swatches_) {
            if (!swatch || !swatch->hasFocus() || !swatch->keyboardFocusVisible())
                continue;
            const QRect popupRect(swatch->mapTo(this, QPoint(0, 0)), swatch->size());
            painter.drawRoundedRect(QRectF(popupRect).adjusted(-2, -2, 2, 2), 6, 6);
        }
    }

private:
    void selectColor(int index, bool moveFocus, Qt::FocusReason reason = Qt::OtherFocusReason)
    {
        const int normalized = Colors::normalizeIndex(index);
        view_->setChosenColorIndex(normalized);
        sync();
        if (moveFocus)
            swatches_[static_cast<std::size_t>(normalized)]->setFocus(reason);
    }

    SpaceView *view_;
    QWidget *paletteGroup_;
    std::array<PaletteSwatch *, Colors::paletteSize> swatches_{};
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

int SpaceView::complementaryColorIndex() const
{
    return Colors::complementaryIndex(chosenColorIndex_);
}

QColor SpaceView::chosenColor() const
{
    return Colors::chosenColor(chosenColorIndex_);
}

QColor SpaceView::complementaryColor() const
{
    return Colors::complementaryColor(chosenColorIndex_);
}

QColor SpaceView::jelenpontColor() const
{
    if (!alternatingEnabled_)
        return chosenColor();
    const qint64 bounded = std::clamp<qint64>(simulationFrame_, 0, finalFrame);
    const qint64 impulse = bounded / framesPerSecond;
    return impulse % 2 == 0 ? chosenColor() : complementaryColor();
}

void SpaceView::setResolution(int resolution)
{
    const bool offered = resolution == 1 || resolution == 2 || resolution == 5 || resolution == 10;
    const int normalized = offered ? resolution : 1;
    if (resolution_ == normalized)
        return;
    resolution_ = normalized;
    update();
}

void SpaceView::setAlternatingEnabled(bool enabled)
{
    if (alternatingEnabled_ == enabled)
        return;
    alternatingEnabled_ = enabled;
    update();
}

void SpaceView::setComplementaryDisplayEnabled(bool enabled)
{
    if (complementaryDisplayEnabled_ == enabled)
        return;
    complementaryDisplayEnabled_ = enabled;
    update();
}

void SpaceView::setChosenColorIndex(int index)
{
    const int normalized = Colors::normalizeIndex(index);
    if (chosenColorIndex_ == normalized)
        return;
    chosenColorIndex_ = normalized;
    popup_->sync();
    update();
    popup_->announceColorPair();
}

void SpaceView::setAv(double value)
{
    if (!std::isfinite(value) || value < 0)
        return;
    av_ = value;
    if (popup_ && popup_->isVisible())
        popup_->sync();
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
    const auto geometry = simulationGeometry(simulationFrame_, av_, resolution_);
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

    const QColor chosen = chosenColor();
    const QColor complementary = complementaryColor();
    const QColor pointColor = jelenpontColor();
    const double scale = devicePixelRatioF();
    const auto geometry = simulationGeometry(simulationFrame_, av_, resolution_);
    const double logicalPixelsPerWorld = 60.0 * std::exp2(log2Zoom_) / scale;

    if (shadingOrientation_ != orientation_ || shadingAv_ != av_ ||
        shadingColor_ != chosen || shadingComplementaryColor_ != complementary) {
        shellShadings_.clear();
        shadingOrientation_ = orientation_;
        shadingAv_ = av_;
        shadingColor_ = chosen;
        shadingComplementaryColor_ = complementary;
    }
    auto shadingFor = [&](const QVector3D &light, const QColor &color) {
        for (const auto &entry : shellShadings_) {
            if (entry.light == light && entry.color == color)
                return entry.image;
        }
        QColor shell = color;
        shell.setAlphaF(0.2);
        const QImage image = litHemisphere(light, shell);
        shellShadings_.append({light, color, image});
        return image;
    };

    for (auto it = geometry.waves.crbegin(); it != geometry.waves.crend(); ++it) {
        const ImpulseRendering rendering =
            impulseRendering(*it, alternatingEnabled_, chosenColorIndex_, complementaryDisplayEnabled_);
        if (!rendering.rendered)
            continue;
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
        const QImage shellSurface = shadingFor(light, rendering.color);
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
        QColor preview = chosen;
        preview.setAlpha(166);
        painter.setPen(QPen(preview, 1.0));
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
    surface.setColorAt(0.5, pointColor);
    surface.setColorAt(1, pointColor.darker(165));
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
