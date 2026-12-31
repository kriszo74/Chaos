// Created by GPT-6.3 Astra.
#include "space-view.h"
#include "colors.h"
#include "emission.h"
#include "gui/session-driver.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <QAbstractButton>
#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAccessibleWidget>
#include <QApplication>
#include <QEnterEvent>
#include <QFocusEvent>
#include <QFontMetrics>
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
#include <tuple>

namespace {
bool validPointerPosition(const QPointF &position)
{
    if (!std::isfinite(position.x()) || !std::isfinite(position.y()))
        return false;
    return position.x() >= double(std::numeric_limits<int>::min()) &&
           position.x() <= double(std::numeric_limits<int>::max()) &&
           position.y() >= double(std::numeric_limits<int>::min()) &&
           position.y() <= double(std::numeric_limits<int>::max());
}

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
        if (visible)
            mouseFocused_ = false;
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
        switch (event->reason()) {
        case Qt::MouseFocusReason:
            mouseFocused_ = true;
            setKeyboardFocusVisible(false);
            break;
        case Qt::ActiveWindowFocusReason:
            setKeyboardFocusVisible(!mouseFocused_);
            break;
        default:
            mouseFocused_ = false;
            setKeyboardFocusVisible(true);
            break;
        }
        QAbstractButton::focusInEvent(event);
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        if (event->reason() != Qt::ActiveWindowFocusReason) {
            mouseFocused_ = false;
            setKeyboardFocusVisible(false);
        }
        QAbstractButton::focusOutEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            mouseFocused_ = true;
            setKeyboardFocusVisible(false);
            setFocus(Qt::MouseFocusReason);
        }
        QAbstractButton::mousePressEvent(event);
    }

private:
    int index_;
    QColor color_;
    bool hovered_ = false;
    bool mouseFocused_ = false;
    bool keyboardFocusVisible_ = false;
};

class ResolutionSegment : public QAbstractButton
{
public:
    explicit ResolutionSegment(int level, QWidget *parent)
        : QAbstractButton(parent), level_(level)
    {
        setObjectName(QStringLiteral("resolution-%1").arg(level));
        setCheckable(true);
        setAutoExclusive(true);
        setFixedSize(70, 32);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::ClickFocus);
    }

    int resolutionLevel() const { return level_; }
    bool keyboardFocusVisible() const { return keyboardFocusVisible_; }
    void setKeyboardFocusVisible(bool visible)
    {
        if (visible)
            mouseFocused_ = false;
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
        const QRectF bounds(rect());
        painter.setPen(QPen(QColor(0x4B, 0x58, 0x73), 1));
        painter.setBrush(QColor(0x0B, 0x11, 0x20));
        painter.drawRoundedRect(bounds.adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);

        if (isChecked() || hovered_) {
            painter.setPen(QPen(Qt::white, 1));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(bounds.adjusted(1.5, 1.5, -1.5, -1.5), 3, 3);
        }

        QFont labelFont = font();
        labelFont.setPixelSize(13);
        labelFont.setWeight(QFont::DemiBold);
        painter.setFont(labelFont);
        const QFontMetrics metrics(labelFont);
        const QString numeral = QString::number(level_);
        const int textWidth = metrics.horizontalAdvance(numeral);
        const int checkWidth = isChecked() ? 12 + 4 : 0;
        const int startX = (width() - (textWidth + checkWidth)) / 2;
        if (isChecked()) {
            QPainterPath check;
            const QPointF center(startX + 6.0, height() / 2.0);
            check.moveTo(center.x() - 5.0, center.y());
            check.lineTo(center.x() - 1.0, center.y() + 5.0);
            check.lineTo(center.x() + 5.0, center.y() - 5.0);
            painter.setPen(QPen(Qt::white, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(check);
        }
        painter.setPen(QColor(0xF2, 0xF5, 0xFA));
        painter.drawText(QRect(startX + checkWidth, 0, textWidth, height()), Qt::AlignCenter, numeral);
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
        switch (event->reason()) {
        case Qt::MouseFocusReason:
            mouseFocused_ = true;
            setKeyboardFocusVisible(false);
            break;
        case Qt::ActiveWindowFocusReason:
            setKeyboardFocusVisible(!mouseFocused_);
            break;
        default:
            mouseFocused_ = false;
            setKeyboardFocusVisible(true);
            break;
        }
        QAbstractButton::focusInEvent(event);
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        if (event->reason() != Qt::ActiveWindowFocusReason) {
            mouseFocused_ = false;
            setKeyboardFocusVisible(false);
        }
        QAbstractButton::focusOutEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            mouseFocused_ = true;
            setKeyboardFocusVisible(false);
            setFocus(Qt::MouseFocusReason);
            QAbstractButton::mousePressEvent(event);
        } else {
            event->accept();
        }
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton)
            QAbstractButton::mouseReleaseEvent(event);
        else
            event->accept();
    }

    void nextCheckState() override {}

private:
    int level_;
    bool hovered_ = false;
    bool mouseFocused_ = false;
    bool keyboardFocusVisible_ = false;
};

class ResolutionGroupAccessible : public QAccessibleWidget
{
public:
    explicit ResolutionGroupAccessible(QWidget *widget)
        : QAccessibleWidget(widget, QAccessible::Grouping)
    {
    }

    QString text(QAccessible::Text type) const override
    {
        if (type == QAccessible::Name)
            return widget()->accessibleName();
        if (type == QAccessible::Description)
            return widget()->accessibleDescription();
        return QAccessibleWidget::text(type);
    }
};

class ResolutionSegmentAccessible : public QAccessibleWidget
{
public:
    explicit ResolutionSegmentAccessible(QWidget *widget)
        : QAccessibleWidget(widget, QAccessible::RadioButton)
    {
    }

    QString text(QAccessible::Text type) const override
    {
        if (type == QAccessible::Name)
            return widget()->accessibleName();
        if (type == QAccessible::Description)
            return widget()->accessibleDescription();
        return QAccessibleWidget::text(type);
    }

    QAccessible::State state() const override
    {
        QAccessible::State state = QAccessibleWidget::state();
        const auto *button = static_cast<QAbstractButton *>(widget());
        state.checkable = true;
        state.checked = button->isChecked();
        state.focusable = button->focusPolicy() != Qt::NoFocus;
        state.focused = button->hasFocus();
        state.disabled = !button->isEnabled();
        return state;
    }

    QStringList actionNames() const override
    {
        auto *button = static_cast<QAbstractButton *>(widget());
        if (!button->isEnabled())
            return {};
        return {QAccessibleActionInterface::pressAction(),
                QAccessibleActionInterface::toggleAction()};
    }

    void doAction(const QString &actionName) override
    {
        auto *button = static_cast<QAbstractButton *>(widget());
        if (!button->isEnabled())
            return;
        if (actionName == QAccessibleActionInterface::pressAction() ||
            actionName == QAccessibleActionInterface::toggleAction())
            button->click();
    }

    QStringList keyBindingsForAction(const QString &actionName) const override
    {
        if (actionName == QAccessibleActionInterface::pressAction() ||
            actionName == QAccessibleActionInterface::toggleAction())
            return {QStringLiteral("Space")};
        return {};
    }
};

QAccessibleInterface *popupAccessibleFactory(const QString &, QObject *object)
{
    if (auto *segment = dynamic_cast<ResolutionSegment *>(object))
        return new ResolutionSegmentAccessible(segment);
    if (auto *swatch = dynamic_cast<PaletteSwatch *>(object))
        return new ResolutionSegmentAccessible(swatch);
    if (auto *widget = qobject_cast<QWidget *>(object)) {
        if (widget->objectName() == QLatin1String("resolution-group") ||
            widget->objectName() == QLatin1String("color-palette"))
            return new ResolutionGroupAccessible(widget);
    }
    return nullptr;
}

void installPopupAccessibleFactory()
{
    static const bool installed = [] {
        QAccessible::installFactory(popupAccessibleFactory);
        return true;
    }();
    Q_UNUSED(installed);
}

} // namespace

class SourcePopup : public QWidget
{
public:
    explicit SourcePopup(SpaceView *view) : QWidget(view), view_(view)
    {
        installPopupAccessibleFactory();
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
        connect(close, &QToolButton::clicked, this, [this] { view_->closeSourcePopup(); });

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
        slider_->setAccessibleName(QStringLiteral("AV"));
        field_ = new QLineEdit(this);
        field_->setObjectName("av-field");
        field_->setAlignment(Qt::AlignRight);
        field_->setGeometry(168, 128, 64, 28);
        field_->setFocusPolicy(Qt::StrongFocus);
        field_->setAccessibleName(QStringLiteral("AV"));
        field_->setContextMenuPolicy(Qt::NoContextMenu);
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

class ResolutionPopup : public QWidget
{
public:
    explicit ResolutionPopup(SpaceView *view) : QWidget(view), view_(view)
    {
        installPopupAccessibleFactory();
        setObjectName("resolution-popup");
        setFixedSize(244, 136);
        setCursor(Qt::ArrowCursor);
        setStyleSheet("#resolution-popup { background:#171d2d; border:1px solid #38425a; border-radius:8px; }"
                      "QLabel#resolution-title { color:#f2f5fa; font-size:13px; font-weight:600; }"
                      "QLabel#resolution-current-label { color:#aab3c5; font-size:12px; }"
                      "QLabel#resolution-current { color:#f2f5fa; font-size:13px; font-weight:600; }"
                      "QLabel#resolution-helper { color:#aab3c5; font-size:12px; }"
                      "QToolButton { color:white; border:0; border-radius:4px; font-size:18px; }"
                      "QToolButton:hover { background:rgba(255,255,255,25); }");
        auto *title = new QLabel(QString::fromUtf8("Felbontás"), this);
        title->setObjectName("resolution-title");
        title->setGeometry(12, 12, 150, 24);
        title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        close_ = new QToolButton(this);
        close_->setObjectName("resolution-close");
        close_->setText(QString::fromUtf8("×"));
        close_->setAccessibleName("Close");
        close_->setCursor(Qt::PointingHandCursor);
        close_->setFocusPolicy(Qt::StrongFocus);
        close_->setGeometry(208, 12, 24, 24);
        connect(close_, &QToolButton::clicked, this, [this] { view_->closeResolutionPopup(); });

        auto *currentLabel = new QLabel(QString::fromUtf8("Jelenlegi szint"), this);
        currentLabel->setObjectName("resolution-current-label");
        currentLabel->setGeometry(12, 44, 120, 18);
        currentLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        current_ = new QLabel(this);
        current_->setObjectName("resolution-current");
        current_->setGeometry(120, 44, 112, 18);
        current_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        current_->setFocusPolicy(Qt::NoFocus);
        current_->setAccessibleName(QStringLiteral("Current resolution level"));

        group_ = new QWidget(this);
        group_->setObjectName("resolution-group");
        group_->setGeometry(12, 70, 220, 32);
        group_->setFocusPolicy(Qt::NoFocus);
        group_->setAccessibleName(QStringLiteral("Resolution"));
        group_->setAccessibleDescription(QString::fromUtf8("1 = alapértelmezés (nem választható)"));

        const std::array<int, 3> levels{2, 5, 10};
        for (int index = 0; index < 3; ++index) {
            const int level = levels[static_cast<std::size_t>(index)];
            auto *segment = new ResolutionSegment(level, group_);
            segment->setGeometry(index * 75, 0, 70, 32);
            segment->setAccessibleName(QStringLiteral("Resolution %1").arg(level));
            segment->setAccessibleDescription(
                QStringLiteral("Shells per simulation time unit: %1").arg(level));
            segment->installEventFilter(this);
            connect(segment, &QAbstractButton::clicked, this,
                    [this, level] { selectResolution(level, false); });
            segments_[static_cast<std::size_t>(index)] = segment;
        }

        auto *helper = new QLabel(QString::fromUtf8("1 = alapértelmezés (nem választható)"), this);
        helper->setObjectName("resolution-helper");
        helper->setGeometry(12, 110, 220, 12);
        helper->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        sync();
        hide();
    }

    void sync()
    {
        const int level = view_->resolution();
        current_->setText(level == 1 ? QString::fromUtf8("1 (alapértelmezés)") : QString::number(level));
        current_->setAccessibleDescription(level == 1
                                                ? QStringLiteral("1, baseline fallback, not selectable")
                                                : QString::number(level));
        for (ResolutionSegment *segment : segments_) {
            if (segment)
                segment->setAutoExclusive(false);
        }
        for (ResolutionSegment *segment : segments_) {
            if (!segment)
                continue;
            const int segmentLevel = segment->resolutionLevel();
            segment->setChecked(level == segmentLevel);
            const bool roving = (level == segmentLevel) || (level == 1 && segmentLevel == 2);
            segment->setFocusPolicy(roving ? Qt::StrongFocus : Qt::ClickFocus);
        }
        for (ResolutionSegment *segment : segments_) {
            if (segment)
                segment->setAutoExclusive(true);
        }
        update();
    }

    void announceResolution() const
    {
        const int level = view_->resolution();
        const QString text = level == 1 ? QStringLiteral("Resolution 1, baseline fallback")
                                        : QStringLiteral("Resolution %1").arg(level);
        QAccessibleAnnouncementEvent event(group_, text);
        QAccessible::updateAccessibility(&event);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        auto *segment = dynamic_cast<ResolutionSegment *>(watched);
        if (segment && event->type() == QEvent::KeyPress) {
            const auto *key = static_cast<QKeyEvent *>(event);
            const int index = segmentIndex(segment);
            int targetIndex = index;
            switch (key->key()) {
            case Qt::Key_Left:
                targetIndex = (index + 2) % 3;
                break;
            case Qt::Key_Right:
                targetIndex = (index + 1) % 3;
                break;
            case Qt::Key_Home:
                targetIndex = 0;
                break;
            case Qt::Key_End:
                targetIndex = 2;
                break;
            case Qt::Key_Space:
            case Qt::Key_Return:
            case Qt::Key_Enter:
                segment->setKeyboardFocusVisible(true);
                selectResolution(segment->resolutionLevel(), false);
                return true;
            case Qt::Key_Up:
            case Qt::Key_Down:
                return true;
            default:
                return QWidget::eventFilter(watched, event);
            }
            if (targetIndex == index) {
                segment->setKeyboardFocusVisible(true);
                selectResolution(segment->resolutionLevel(), false);
                return true;
            }
            ResolutionSegment *target = segments_[static_cast<std::size_t>(targetIndex)];
            target->setKeyboardFocusVisible(true);
            selectResolution(target->resolutionLevel(), true, Qt::OtherFocusReason);
            return true;
        }
        return QWidget::eventFilter(watched, event);
    }

    void mousePressEvent(QMouseEvent *event) override { event->accept(); }
    void mouseReleaseEvent(QMouseEvent *event) override { event->accept(); }

    void paintEvent(QPaintEvent *event) override
    {
        QWidget::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(0x40, 0xE0, 0xD0), 2));
        for (auto *segment : segments_) {
            if (!segment || !segment->hasFocus() || !segment->keyboardFocusVisible())
                continue;
            const QRect segmentRect(segment->mapTo(this, QPoint(0, 0)), segment->size());
            painter.drawRoundedRect(QRectF(segmentRect).adjusted(-2, -2, 2, 2), 6, 6);
        }
    }

private:
    int segmentIndex(const ResolutionSegment *segment) const
    {
        for (int index = 0; index < 3; ++index) {
            if (segments_[static_cast<std::size_t>(index)] == segment)
                return index;
        }
        return 0;
    }

    ResolutionSegment *segmentForLevel(int level) const
    {
        for (auto *segment : segments_) {
            if (segment && segment->resolutionLevel() == level)
                return segment;
        }
        return nullptr;
    }

    void selectResolution(int level, bool moveFocus, Qt::FocusReason reason = Qt::OtherFocusReason)
    {
        ResolutionSegment *target = segmentForLevel(level);
        if (!target)
            return;
        view_->setResolution(level);
        if (moveFocus)
            target->setFocus(reason);
    }

    SpaceView *view_;
    QWidget *group_;
    std::array<ResolutionSegment *, 3> segments_{};
    QToolButton *close_;
    QLabel *current_;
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

qint64 intersectionArea(const QRect &a, const QRect &b)
{
    const QRect intersection = a.intersected(b);
    return intersection.isEmpty() ? 0 : qint64(intersection.width()) * intersection.height();
}

struct PlacementObstacles
{
    QRect controls;
    QRect sourcePopup;
    QRect sourceClose;
    QRect sourceTarget;
};

using PlacementScore = std::tuple<int, qint64, int, int, qint64, int, qint64, int, qint64>;

PlacementScore placementScore(const QRect &candidate, const PlacementObstacles &obstacles, int rank,
                              qint64 distance)
{
    const bool controlsHit = !obstacles.controls.isNull() && candidate.intersects(obstacles.controls);
    const qint64 controlsArea = controlsHit ? intersectionArea(candidate, obstacles.controls) : 0;
    const bool sourceHit = !obstacles.sourcePopup.isNull() && candidate.intersects(obstacles.sourcePopup);
    const int closeCovered = sourceHit && !obstacles.sourceClose.isNull() &&
                             candidate.contains(obstacles.sourceClose);
    const qint64 sourceArea = sourceHit ? intersectionArea(candidate, obstacles.sourcePopup) : 0;
    const bool targetHit = !obstacles.sourceTarget.isNull() && candidate.intersects(obstacles.sourceTarget);
    const qint64 targetArea = targetHit ? intersectionArea(candidate, obstacles.sourceTarget) : 0;
    return std::make_tuple(controlsHit ? 1 : 0, controlsArea, sourceHit ? 1 : 0, closeCovered,
                           sourceArea, targetHit ? 1 : 0, targetArea, rank, distance);
}

struct PlacementCandidate
{
    QPoint point;
    int rank = 2;
};

void addPlacementCandidate(QList<PlacementCandidate> &candidates, const QPoint &raw, int rank,
                           const QRect &bounds)
{
    const QPoint clamped(std::clamp(raw.x(), bounds.left(), bounds.right()),
                         std::clamp(raw.y(), bounds.top(), bounds.bottom()));
    for (auto &candidate : candidates) {
        if (candidate.point == clamped) {
            candidate.rank = std::min(candidate.rank, rank);
            return;
        }
    }
    candidates.append({clamped, rank});
}

QList<int> placementAxes(const QList<QRect> &obstacles, int current, int viewExtent, int popupExtent)
{
    const int minPosition = 8;
    const int maxPosition = std::max(8, viewExtent - popupExtent - 8);
    QList<int> positions{std::clamp(current, minPosition, maxPosition), minPosition, maxPosition};
    for (const QRect &obstacle : obstacles) {
        if (obstacle.isNull())
            continue;
        positions << std::clamp(obstacle.left() - popupExtent, minPosition, maxPosition)
                  << std::clamp(obstacle.right() + 1, minPosition, maxPosition);
    }
    return positions;
}

QList<int> placementVerticalAxes(const QList<QRect> &obstacles, int current, int viewExtent,
                                 int popupExtent)
{
    const int minPosition = 8;
    const int maxPosition = std::max(8, viewExtent - popupExtent - 8);
    QList<int> positions{std::clamp(current, minPosition, maxPosition), minPosition, maxPosition};
    for (const QRect &obstacle : obstacles) {
        if (obstacle.isNull())
            continue;
        positions << std::clamp(obstacle.top() - popupExtent, minPosition, maxPosition)
                  << std::clamp(obstacle.bottom() + 1, minPosition, maxPosition);
    }
    return positions;
}
} // namespace

SpaceView::SpaceView(QWidget *parent)
    : QWidget(parent), popup_(new SourcePopup(this)), resolutionPopup_(new ResolutionPopup(this))
{
    setMouseTracking(true);
    qApp->installEventFilter(this);
}

void SpaceView::setPreviewCount(int count)
{
    if (sessionDriver_)
        return;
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
    if (sessionView_)
        return sessionView_->roles.source == chaos::interaction::SourceRole::Chosen
            ? chosenColor() : complementaryColor();
    return sourceColor(simulationFrame_, alternatingEnabled_, chosenColorIndex_);
}

void SpaceView::setResolution(int resolution)
{
    if (sessionDriver_) {
        sessionDriver_->setResolution(resolution);
        return;
    }
    const bool offered = resolution == 1 || resolution == 2 || resolution == 5 || resolution == 10;
    const int normalized = offered ? resolution : 1;
    if (resolution_ == normalized)
        return;
    resolution_ = normalized;
    if (resolutionPopup_) {
        resolutionPopup_->sync();
        if (resolutionPopup_->isVisible())
            resolutionPopup_->announceResolution();
    }
    update();
}

void SpaceView::setAlternatingEnabled(bool enabled)
{
    if (sessionDriver_)
        return;
    if (alternatingEnabled_ == enabled)
        return;
    alternatingEnabled_ = enabled;
    update();
}

void SpaceView::setComplementaryDisplayEnabled(bool enabled)
{
    if (sessionDriver_)
        return;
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
    if (sessionDriver_) {
        sessionDriver_->setAv(value);
        return;
    }
    if (!std::isfinite(value) || value < 0)
        return;
    av_ = value;
    if (popup_ && popup_->isVisible())
        popup_->sync();
    update();
}

void SpaceView::setPhase(RunPhase phase)
{
    if (sessionDriver_)
        return;
    if (phase_ == phase)
        return;
    phase_ = phase;
    if (phase != RunPhase::Held) {
        closeSourcePopup();
        closeResolutionPopup();
    }
    update();
}

void SpaceView::attachSession(SessionDriver *driver)
{
    sessionDriver_ = driver;
    if (driver)
        publishSessionView(driver->view());
    else
        sessionView_.reset();
}

void SpaceView::applySessionViewState(const chaos::interaction::FrameView &view)
{
    const auto previousPhase = phase_;
    const int previousResolution = resolution_;
    const double previousAv = av_;
    sessionView_ = view;
    phase_ = view.snapshot.phase;
    simulationFrame_ = view.snapshot.frame;
    av_ = view.snapshot.av;
    resolution_ = view.snapshot.resolution;
    alternatingEnabled_ = view.snapshot.alternating;
    complementaryDisplayEnabled_ = view.complementaryDisplay;
    previewCount_ = view.previewCount;
    if (phase_ != previousPhase && phase_ != RunPhase::Held) {
        closeSourcePopup();
        closeResolutionPopup();
    }
    if (av_ != previousAv && popup_ && popup_->isVisible())
        popup_->sync();
    if (resolutionPopup_ && resolution_ != previousResolution) {
        resolutionPopup_->sync();
        if (resolutionPopup_->isVisible())
            resolutionPopup_->announceResolution();
    }
}

void SpaceView::publishSessionView(const chaos::interaction::FrameView &view)
{
    applySessionViewState(view);
    update();
}

void SpaceView::presentSessionView(const chaos::interaction::FrameView &view,
                                   const chaos::interaction::SessionEffects &effects)
{
    applySessionViewState(view);
    if (effects.requestRepaint || effects.phaseChanged || effects.runStarted)
        update();
    applySessionEffects(effects);
}

void SpaceView::applySessionEffects(const chaos::interaction::SessionEffects &effects)
{
    if (effects.sourcePopupRequested)
        openSourcePopup();
    if (effects.resolutionPopupRequested) {
        const QPoint anchor = pendingResolutionAnchor_.value_or(rect().center());
        pendingResolutionAnchor_.reset();
        openResolutionPopup(anchor);
    }
}

void SpaceView::openSourcePopup()
{
    if (popup_->isVisible()) {
        setLastInteractedPopup(popup_);
        return;
    }
    popup_->sync();
    const auto center = sourcePosition();
    const int above = qRound(center.y()) - 24 - popup_->height();
    popup_->move(qRound(center.x()) - popup_->width() / 2,
                 above >= 8 ? above : qRound(center.y()) + 24);
    clampPopup();
    popup_->show();
    setLastInteractedPopup(popup_);
}

void SpaceView::closeSourcePopup()
{
    QWidget *focusWidget = QApplication::focusWidget();
    const bool hadFocus = popup_->isVisible() && focusWidget &&
                          (focusWidget == popup_ || popup_->isAncestorOf(focusWidget));
    popup_->hide();
    if (lastInteractedPopup_ == popup_)
        lastInteractedPopup_ = resolutionPopup_->isVisible() ? static_cast<QWidget *>(resolutionPopup_) : nullptr;
    if (hadFocus) {
        if (resolutionPopup_->isVisible()) {
            if (auto *close = resolutionPopup_->findChild<QToolButton *>("resolution-close"))
                close->setFocus(Qt::OtherFocusReason);
        } else {
            setFocus(Qt::OtherFocusReason);
        }
    }
}

void SpaceView::closeResolutionPopup()
{
    QWidget *focusWidget = QApplication::focusWidget();
    const bool hadFocus = resolutionPopup_->isVisible() && focusWidget &&
                          (focusWidget == resolutionPopup_ || resolutionPopup_->isAncestorOf(focusWidget));
    resolutionPopup_->hide();
    if (lastInteractedPopup_ == resolutionPopup_)
        lastInteractedPopup_ = popup_->isVisible() ? static_cast<QWidget *>(popup_) : nullptr;
    if (hadFocus) {
        if (popup_->isVisible()) {
            if (auto *close = popup_->findChild<QToolButton *>("source-close"))
                close->setFocus(Qt::OtherFocusReason);
        } else {
            setFocus(Qt::OtherFocusReason);
        }
    }
}

QQuaternion SpaceView::currentOrientation() const
{
    if (!sessionView_)
        return orientation_;
    const auto &q = sessionView_->orientation;
    return QQuaternion(static_cast<float>(q.w), static_cast<float>(q.x),
                       static_cast<float>(q.y), static_cast<float>(q.z));
}

double SpaceView::currentLog2Zoom() const
{
    return sessionView_ ? sessionView_->log2Zoom : log2Zoom_;
}

chaos::interaction::HitTarget SpaceView::hitTargetAt(const QPointF &position) const
{
    if (!validPointerPosition(position))
        return chaos::interaction::HitTarget::Scene;
    const QPoint point = position.toPoint();
    if (popupAt(point))
        return chaos::interaction::HitTarget::Overlay;
    const QRect controls = controlsRect();
    if (!controls.isNull() && controls.contains(point))
        return chaos::interaction::HitTarget::Overlay;
    if (sourceContains(position))
        return chaos::interaction::HitTarget::Source;
    return chaos::interaction::HitTarget::Scene;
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

QRect SpaceView::sourceTargetRect() const
{
    const QPointF position = sourcePosition();
    return QRect(qRound(position.x()) - 12, qRound(position.y()) - 12, 24, 24);
}

QRect SpaceView::controlsRect() const
{
    const auto *controls = findChild<QWidget *>("run-controls");
    return controls ? controls->geometry() : QRect();
}

QRect SpaceView::sourceCloseRect() const
{
    if (!popup_->isVisible())
        return QRect();
    if (auto *close = popup_->findChild<QToolButton *>("source-close"))
        return QRect(close->mapTo(this, QPoint(0, 0)), close->size());
    return QRect(popup_->geometry().topLeft() + QPoint(208, 12), QSize(24, 24));
}

QPoint SpaceView::placeResolutionPopup(const QPoint &anchor) const
{
    const int popupWidth = resolutionPopup_->width();
    const int popupHeight = resolutionPopup_->height();
    const int minX = 8;
    const int maxX = std::max(minX, width() - popupWidth - 8);
    const int minY = 8;
    const int maxY = std::max(minY, height() - popupHeight - 8);
    const QRect bounds(QPoint(minX, minY), QPoint(maxX, maxY));

    const int centeredX = anchor.x() - popupWidth / 2;
    const int aboveY = anchor.y() - 12 - popupHeight;
    const int belowY = anchor.y() + 12;
    const int aboveRank = aboveY >= minY && aboveY <= maxY ? 0 : 2;
    const int belowRank = belowY >= minY && belowY <= maxY ? 1 : 2;

    QList<PlacementCandidate> candidates;
    addPlacementCandidate(candidates, QPoint(centeredX, aboveY), aboveRank, bounds);
    addPlacementCandidate(candidates, QPoint(centeredX, belowY), belowRank, bounds);

    const QRect controls = controlsRect();
    const QRect sourcePopup = popup_->isVisible() ? popup_->geometry() : QRect();
    const QRect sourceTarget = sourceTargetRect();
    QList<QRect> obstacles;
    if (!controls.isNull())
        obstacles.append(controls);
    if (!sourcePopup.isNull())
        obstacles.append(sourcePopup);
    if (!sourceTarget.isNull())
        obstacles.append(sourceTarget);

    const QList<int> xs = placementAxes(obstacles, centeredX, width(), popupWidth);
    const QList<int> ys = placementVerticalAxes(obstacles, aboveY, height(), popupHeight);
    for (int x : xs) {
        for (int y : ys)
            addPlacementCandidate(candidates, QPoint(x, y), 2, bounds);
    }
    addPlacementCandidate(candidates, QPoint(centeredX, belowY), belowRank, bounds);

    const PlacementObstacles scoringObstacles{controls, sourcePopup, sourceCloseRect(), sourceTarget};
    QPoint bestPoint;
    PlacementScore bestScore;
    bool hasBest = false;
    for (const PlacementCandidate &candidate : candidates) {
        const qint64 dx = candidate.point.x() + popupWidth / 2 - anchor.x();
        const qint64 dy = candidate.point.y() + popupHeight / 2 - anchor.y();
        const qint64 distance = dx * dx + dy * dy;
        const QRect candidateRect(candidate.point, resolutionPopup_->size());
        const PlacementScore score =
            placementScore(candidateRect, scoringObstacles, candidate.rank, distance);
        if (!hasBest || score < bestScore) {
            hasBest = true;
            bestScore = score;
            bestPoint = candidate.point;
        }
    }
    return hasBest ? bestPoint : QPoint(minX, minY);
}

QPoint SpaceView::clampResolutionPopupPosition(const QPoint &current) const
{
    const int popupWidth = resolutionPopup_->width();
    const int popupHeight = resolutionPopup_->height();
    const int minX = 8;
    const int maxX = std::max(minX, width() - popupWidth - 8);
    const int minY = 8;
    const int maxY = std::max(minY, height() - popupHeight - 8);
    const QRect bounds(QPoint(minX, minY), QPoint(maxX, maxY));

    const QRect controls = controlsRect();
    const QRect sourcePopup = popup_->isVisible() ? popup_->geometry() : QRect();
    const QRect sourceTarget = sourceTargetRect();
    QList<QRect> obstacles;
    if (!controls.isNull())
        obstacles.append(controls);
    if (!sourcePopup.isNull())
        obstacles.append(sourcePopup);
    if (!sourceTarget.isNull())
        obstacles.append(sourceTarget);

    const QList<int> xs = placementAxes(obstacles, current.x(), width(), popupWidth);
    const QList<int> ys = placementVerticalAxes(obstacles, current.y(), height(), popupHeight);
    QList<PlacementCandidate> candidates;
    for (int x : xs) {
        for (int y : ys)
            addPlacementCandidate(candidates, QPoint(x, y), 0, bounds);
    }

    const PlacementObstacles scoringObstacles{controls, sourcePopup, sourceCloseRect(), sourceTarget};
    PlacementScore bestScore;
    QPoint bestPoint = QPoint(std::clamp(current.x(), minX, maxX), std::clamp(current.y(), minY, maxY));
    bool hasBest = false;
    for (const PlacementCandidate &candidate : candidates) {
        const qint64 dx = qint64(candidate.point.x()) - current.x();
        const qint64 dy = qint64(candidate.point.y()) - current.y();
        const qint64 distance = dx * dx + dy * dy;
        const QRect candidateRect(candidate.point, resolutionPopup_->size());
        const PlacementScore score =
            placementScore(candidateRect, scoringObstacles, 0, distance);
        if (!hasBest || score < bestScore) {
            hasBest = true;
            bestScore = score;
            bestPoint = candidate.point;
        }
    }
    return bestPoint;
}

void SpaceView::openResolutionPopup(const QPoint &anchor)
{
    if (!resolutionPopup_ || resolutionPopup_->isVisible())
        return;
    resolutionPopup_->sync();
    resolutionPopup_->move(placeResolutionPopup(anchor));
    resolutionPopup_->show();
    setLastInteractedPopup(resolutionPopup_);
}

void SpaceView::setLastInteractedPopup(QWidget *popup)
{
    if (!popup || !popup->isVisible())
        return;
    lastInteractedPopup_ = popup;
    popup->raise();
}

QWidget *SpaceView::popupContaining(QObject *watched) const
{
    const auto *widget = qobject_cast<QWidget *>(watched);
    if (!widget)
        return nullptr;
    if (widget == resolutionPopup_ || resolutionPopup_->isAncestorOf(widget))
        return resolutionPopup_;
    if (widget == popup_ || popup_->isAncestorOf(widget))
        return popup_;
    return nullptr;
}

QWidget *SpaceView::popupAt(const QPoint &viewPoint) const
{
    if (lastInteractedPopup_ == resolutionPopup_ && resolutionPopup_->isVisible() &&
        resolutionPopup_->geometry().contains(viewPoint))
        return resolutionPopup_;
    if (lastInteractedPopup_ == popup_ && popup_->isVisible() &&
        popup_->geometry().contains(viewPoint))
        return popup_;
    if (resolutionPopup_->isVisible() && resolutionPopup_->geometry().contains(viewPoint))
        return resolutionPopup_;
    if (popup_->isVisible() && popup_->geometry().contains(viewPoint))
        return popup_;
    return nullptr;
}

bool SpaceView::rightClickIgnoredAt(const QPoint &viewPoint) const
{
    if (resolutionPopup_->isVisible() && resolutionPopup_->geometry().contains(viewPoint))
        return true;
    if (popup_->isVisible() && popup_->geometry().contains(viewPoint))
        return true;
    const QRect controls = controlsRect();
    return !controls.isNull() && controls.contains(viewPoint);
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
    if (resolutionPopup_->isVisible())
        resolutionPopup_->move(clampResolutionPopupPosition(resolutionPopup_->pos()));
}

void SpaceView::closeBothPopups()
{
    QWidget *focusWidget = QApplication::focusWidget();
    const bool focusedInside =
        focusWidget &&
        ((popup_->isVisible() && (focusWidget == popup_ || popup_->isAncestorOf(focusWidget))) ||
         (resolutionPopup_->isVisible() &&
          (focusWidget == resolutionPopup_ || resolutionPopup_->isAncestorOf(focusWidget))));
    popup_->hide();
    resolutionPopup_->hide();
    lastInteractedPopup_ = nullptr;
    if (focusedInside)
        setFocus(Qt::OtherFocusReason);
}

bool SpaceView::focusNextPopupStop(bool forward, QWidget *eventTarget)
{
    QList<QWidget *> stops;
    const auto appendSourceStops = [&] {
        if (auto *close = popup_->findChild<QToolButton *>("source-close"))
            stops.append(close);
        QAbstractButton *selected = nullptr;
        for (auto *button : popup_->findChildren<QAbstractButton *>()) {
            if (button->objectName().startsWith("color-swatch-") && button->isChecked()) {
                selected = button;
                break;
            }
        }
        if (!selected)
            selected = popup_->findChild<QAbstractButton *>("color-swatch-0");
        if (selected)
            stops.append(selected);
        if (auto *slider = popup_->findChild<QSlider *>("av-slider"))
            stops.append(slider);
        if (auto *field = popup_->findChild<QLineEdit *>("av-field"))
            stops.append(field);
    };
    const auto appendResolutionStops = [&] {
        if (auto *close = resolutionPopup_->findChild<QToolButton *>("resolution-close"))
            stops.append(close);
        const int level = resolution();
        const QString name = (level == 2 || level == 5 || level == 10)
                                 ? QStringLiteral("resolution-%1").arg(level)
                                 : QStringLiteral("resolution-2");
        if (auto *segment = resolutionPopup_->findChild<QWidget *>(name))
            stops.append(segment);
    };
    const bool sourceVisible = popup_->isVisible();
    const bool resolutionVisible = resolutionPopup_->isVisible();
    if (sourceVisible && resolutionVisible) {
        if (lastInteractedPopup_ == popup_) {
            appendSourceStops();
            appendResolutionStops();
        } else {
            appendResolutionStops();
            appendSourceStops();
        }
    } else if (resolutionVisible) {
        appendResolutionStops();
    } else if (sourceVisible) {
        appendSourceStops();
    }
    if (stops.isEmpty())
        return false;

    QWidget *focus = QApplication::focusWidget();
    QWidget *current = nullptr;
    const auto belongsToOpenPopup = [&](QWidget *candidate) {
        if (!candidate)
            return false;
        return (sourceVisible && (candidate == popup_ || popup_->isAncestorOf(candidate))) ||
               (resolutionVisible &&
                (candidate == resolutionPopup_ || resolutionPopup_->isAncestorOf(candidate)));
    };
    if (belongsToOpenPopup(focus))
        current = focus;
    else if (belongsToOpenPopup(eventTarget))
        current = eventTarget;

    int index = current ? stops.indexOf(current) : -1;
    if (current && index < 0) {
        if (dynamic_cast<PaletteSwatch *>(current)) {
            for (int i = 0; i < stops.size(); ++i) {
                if (dynamic_cast<PaletteSwatch *>(stops.at(i))) {
                    index = i;
                    break;
                }
            }
        } else if (dynamic_cast<ResolutionSegment *>(current)) {
            for (int i = 0; i < stops.size(); ++i) {
                if (dynamic_cast<ResolutionSegment *>(stops.at(i))) {
                    index = i;
                    break;
                }
            }
        }
    }

    const int count = stops.size();
    int next = 0;
    if (index < 0)
        next = forward ? 0 : count - 1;
    else
        next = (index + (forward ? 1 : count - 1)) % count;
    stops.at(next)->setFocus(forward ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    return true;
}

bool SpaceView::eventFilter(QObject *watched, QEvent *event)
{
    auto *widget = qobject_cast<QWidget *>(watched);
    const bool anyPopupVisible = popup_->isVisible() || resolutionPopup_->isVisible();
    if (!anyPopupVisible || !widget || (widget != this && !isAncestorOf(widget)))
        return QWidget::eventFilter(watched, event);

    if (event->type() == QEvent::FocusIn) {
        if (QWidget *popup = popupContaining(widget)) {
            if (popup->isVisible())
                setLastInteractedPopup(popup);
        }
        return QWidget::eventFilter(watched, event);
    }

    if (event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Escape) {
            QWidget *target = nullptr;
            QWidget *insideTarget = popupContaining(widget);
            if (insideTarget && insideTarget->isVisible()) {
                target = insideTarget;
            } else {
                QWidget *focus = QApplication::focusWidget();
                QWidget *insideFocus = focus ? popupContaining(focus) : nullptr;
                if (insideFocus && insideFocus->isVisible())
                    target = insideFocus;
                else if (lastInteractedPopup_ && lastInteractedPopup_->isVisible())
                    target = lastInteractedPopup_;
                else if (resolutionPopup_->isVisible())
                    target = resolutionPopup_;
                else if (popup_->isVisible())
                    target = popup_;
            }
            if (target == popup_) {
                closeSourcePopup();
                return true;
            }
            if (target == resolutionPopup_) {
                closeResolutionPopup();
                return true;
            }
        }
        const bool backtab = key->key() == Qt::Key_Backtab ||
                             (key->key() == Qt::Key_Tab && (key->modifiers() & Qt::ShiftModifier));
        if (key->key() == Qt::Key_Tab || backtab) {
            if (focusNextPopupStop(!backtab, widget))
                return true;
        }
    }

    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            const QPoint position = mapFromGlobal(mouse->globalPosition().toPoint());
            QWidget *insidePopup = popupContaining(widget);
            bool syntheticPopupClick = false;
            if (!insidePopup && widget == this) {
                insidePopup = popupAt(position);
                syntheticPopupClick = insidePopup != nullptr;
            }
            if (insidePopup) {
                if (insidePopup->isVisible())
                    setLastInteractedPopup(insidePopup);
                if (syntheticPopupClick)
                    return true;
                return QWidget::eventFilter(watched, event);
            }
            const auto *controls = findChild<QWidget *>("run-controls");
            const bool onControls =
                controls && (widget == controls || controls->isAncestorOf(widget));
            const QRect controlsGeometry = controlsRect();
            const bool syntheticControls =
                widget == this && !controlsGeometry.isNull() && controlsGeometry.contains(position);
            if (onControls || syntheticControls) {
                closeBothPopups();
                if (syntheticControls)
                    return true;
                return QWidget::eventFilter(watched, event);
            }
            if (sourceContains(position))
                return QWidget::eventFilter(watched, event);
            closeBothPopups();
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
    scene.worldToView.rotate(currentOrientation());

    const float pixelsPerUnit =
        60.0f * std::exp2(currentLog2Zoom()) / devicePixelRatioF();
    const float halfWidth = 0.5f * width() / pixelsPerUnit;
    const float halfHeight = 0.5f * height() / pixelsPerUnit;
    scene.projection.ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.0f, 20.0f);
    const double sourceX = sessionView_ ? sessionView_->snapshot.sourceX
                                        : simulationGeometry(simulationFrame_, av_, resolution_).sourceX;
    scene.pointPositionWorld = QVector3D(static_cast<float>(sourceX), 0.0f, 0.0f);
    return scene;
}

void SpaceView::setSimulationFrame(qint64 frame)
{
    if (sessionDriver_)
        return;
    simulationFrame_ = frame;
    update();
}

QList<PreviewCircle> SpaceView::previewCircles() const
{
    QList<PreviewCircle> circles;
    const bool previewVisible =
        sessionView_ ? (sessionView_->snapshot.phase == RunPhase::Stopped &&
                        sessionView_->snapshot.frame == 0)
                     : (phase_ == RunPhase::Stopped && simulationFrame_ == 0);
    if (!previewVisible)
        return circles;
    const auto scene = frame();
    if (!scene)
        return circles;
    const int previewCount = sessionView_ ? sessionView_->previewCount : previewCount_;
    const double av = sessionView_ ? sessionView_->snapshot.av : av_;
    const QVector3D xAxis = scene->worldToView.mapVector(QVector3D(1, 0, 0));
    const QPointF origin = projectedPoint(*scene, QVector3D(0, 0, 0));
    for (int i = 1; i <= previewCount; ++i) {
        const double radius = 30.0 * i / previewCount;
        const double offset = av * radius;
        const QPointF center = origin - QPointF(xAxis.x(), -xAxis.y()) * offset;
        circles.append({center, radius});
    }
    return circles;
}

void SpaceView::paintEvent(QPaintEvent *)
{
    const auto paintToken = sessionDriver_ ? sessionDriver_->pendingPaintToken()
                                           : std::nullopt;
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
    const auto geometry = sessionView_ ? SimulationGeometry{} : simulationGeometry(simulationFrame_, av_, resolution_);
    const auto &waves = sessionView_ ? sessionView_->snapshot.waves : geometry.waves;
    const QQuaternion orientation = currentOrientation();
    const double log2Zoom = currentLog2Zoom();
    const double currentAv = sessionView_ ? sessionView_->snapshot.av : av_;
    const double logicalPixelsPerWorld = 60.0 * std::exp2(log2Zoom) / scale;

    if (shadingOrientation_ != orientation || shadingLog2Zoom_ != log2Zoom ||
        shadingAv_ != currentAv || shadingColor_ != chosen ||
        shadingComplementaryColor_ != complementary) {
        shellShadings_.clear();
        shadingOrientation_ = orientation;
        shadingLog2Zoom_ = log2Zoom;
        shadingAv_ = currentAv;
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

    for (auto it = waves.crbegin(); it != waves.crend(); ++it) {
        ImpulseRendering rendering;
        if (sessionView_) {
            const auto index = static_cast<std::size_t>(std::distance(it, waves.crend()) - 1);
            const auto role = sessionView_->roles.shells.at(index);
            if (role == chaos::interaction::ShellRole::Chosen)
                rendering = {true, chosen};
            else if (role == chaos::interaction::ShellRole::Paired)
                rendering = {true, complementary};
        } else {
            rendering = impulseRendering(*it, alternatingEnabled_, chosenColorIndex_, complementaryDisplayEnabled_);
        }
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

    const bool previewVisible =
        sessionView_ ? (sessionView_->snapshot.phase == RunPhase::Stopped &&
                        sessionView_->snapshot.frame == 0)
                     : (phase_ == RunPhase::Stopped && simulationFrame_ == 0);
    if (previewVisible) {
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
    if (sessionDriver_ && paintToken)
        sessionDriver_->painted(*paintToken);
    emit framePainted();
}

namespace {
chaos::interaction::PointerButton pointerButton(Qt::MouseButton button)
{
    if (button == Qt::LeftButton)
        return chaos::interaction::PointerButton::Left;
    if (button == Qt::RightButton)
        return chaos::interaction::PointerButton::Right;
    return chaos::interaction::PointerButton::None;
}

chaos::interaction::PointerButton pointerButtons(Qt::MouseButtons buttons)
{
    using chaos::interaction::PointerButton;
    PointerButton mask = PointerButton::None;
    if (buttons & Qt::LeftButton)
        mask = mask | PointerButton::Left;
    if (buttons & Qt::RightButton)
        mask = mask | PointerButton::Right;
    return mask;
}

chaos::interaction::PointerInput pointerInput(const QMouseEvent *event,
                                             chaos::interaction::PointerAction action,
                                             chaos::interaction::HitTarget target)
{
    chaos::interaction::PointerInput input;
    input.action = action;
    input.changedButton = action == chaos::interaction::PointerAction::Move
                              ? chaos::interaction::PointerButton::None
                              : pointerButton(event->button());
    input.heldMask = pointerButtons(event->buttons());
    input.x = event->position().x();
    input.y = event->position().y();
    input.target = target;
    input.dragThreshold = QApplication::startDragDistance();
    return input;
}
} // namespace

bool SpaceView::event(QEvent *event)
{
    if (sessionDriver_) {
        switch (event->type()) {
        case QEvent::UngrabMouse:
        case QEvent::Hide:
        case QEvent::Close:
        case QEvent::WindowDeactivate: {
            chaos::interaction::PointerInput cancel;
            cancel.action = chaos::interaction::PointerAction::Cancel;
            cancel.target = chaos::interaction::HitTarget::Scene;
            sessionDriver_->dispatch(chaos::interaction::SessionInput::pointerInput(cancel));
            pendingResolutionAnchor_.reset();
            break;
        }
        default:
            break;
        }
    }
    return QWidget::event(event);
}

void SpaceView::mousePressEvent(QMouseEvent *event)
{
    if (pointerButton(event->button()) == chaos::interaction::PointerButton::None) {
        QWidget::mousePressEvent(event);
        return;
    }
    if (sessionDriver_) {
        const QPointF position = event->position();
        if (!validPointerPosition(position)) {
            pendingResolutionAnchor_.reset();
            event->ignore();
            return;
        }
        const auto target = hitTargetAt(position);
        if (event->button() == Qt::RightButton) {
            if (target == chaos::interaction::HitTarget::Overlay)
                pendingResolutionAnchor_.reset();
            else
                pendingResolutionAnchor_ = position.toPoint();
        }
        sessionDriver_->dispatch(chaos::interaction::SessionInput::pointerInput(
            pointerInput(event, chaos::interaction::PointerAction::Press, target)));
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        dragPosition_ = event->position();
        pressPosition_ = event->position();
        sourceClick_ = sourceContains(event->position());
    } else if (event->button() == Qt::RightButton) {
        const QPoint position = event->position().toPoint();
        if (!rightClickIgnoredAt(position) &&
            !(resolutionPopup_ && resolutionPopup_->isVisible()))
            openResolutionPopup(position);
        event->accept();
    } else {
        QWidget::mousePressEvent(event);
    }
}

void SpaceView::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF position = event->position();
    const bool valid = validPointerPosition(position);
    setCursor(valid && sourceContains(position) ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (!valid) {
        event->ignore();
        return;
    }
    if (sessionDriver_) {
        auto target = hitTargetAt(position);
        if (target == chaos::interaction::HitTarget::Overlay &&
            (event->buttons() & Qt::LeftButton))
            target = chaos::interaction::HitTarget::Scene;
        sessionDriver_->dispatch(chaos::interaction::SessionInput::pointerInput(
            pointerInput(event, chaos::interaction::PointerAction::Move, target)));
        return;
    }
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
    if (pointerButton(event->button()) == chaos::interaction::PointerButton::None) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    if (sessionDriver_) {
        const QPointF position = event->position();
        if (!validPointerPosition(position)) {
            chaos::interaction::PointerInput cancel;
            cancel.action = chaos::interaction::PointerAction::Cancel;
            cancel.target = chaos::interaction::HitTarget::Scene;
            sessionDriver_->dispatch(chaos::interaction::SessionInput::pointerInput(cancel));
            event->ignore();
            return;
        }
        const auto target = hitTargetAt(position);
        sessionDriver_->dispatch(chaos::interaction::SessionInput::pointerInput(
            pointerInput(event, chaos::interaction::PointerAction::Release, target)));
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        if (sourceClick_ && sourceContains(event->position()) &&
            (event->position() - pressPosition_).manhattanLength() < QApplication::startDragDistance()) {
            openSourcePopup();
        }
        dragPosition_.reset();
        sourceClick_ = false;
    } else if (event->button() == Qt::RightButton) {
        event->accept();
    } else {
        QWidget::mouseReleaseEvent(event);
    }
}

void SpaceView::wheelEvent(QWheelEvent *event)
{
    if (sessionDriver_) {
        chaos::interaction::WheelInput input;
        input.angleX = event->angleDelta().x();
        input.angleY = event->angleDelta().y();
        input.pixelX = event->pixelDelta().x();
        input.pixelY = event->pixelDelta().y();
        sessionDriver_->dispatch(chaos::interaction::SessionInput::wheelInput(input));
        if (event->angleDelta().y() == 0 && event->pixelDelta().y() == 0)
            event->ignore();
        else
            event->accept();
        return;
    }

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
