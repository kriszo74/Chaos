// Created by GPT-6.1 Terra.
#include "run-controls.h"
#include "emission.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>
#include <QToolButton>

#include <algorithm>

namespace {
constexpr int bottomMargin = 12;

enum class IconKind { Play, Pause, Stop };

class IconButton : public QToolButton
{
public:
    explicit IconButton(IconKind icon, QWidget *parent) : QToolButton(parent), icon_(icon)
    {
        setFixedSize(40, 40);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::PointingHandCursor);
    }

    void setIcon(IconKind icon)
    {
        if (icon_ == icon)
            return;
        icon_ = icon;
        update();
    }

    void setSelected(bool selected) { selected_ = selected; update(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(Qt::white, 2));
        painter.setBrush(Qt::NoBrush);
        if (selected_)
            painter.drawRoundedRect(QRectF(1, 1, width() - 2, height() - 2), 4, 4);
        switch (icon_) {
        case IconKind::Play: {
            QPolygonF triangle;
            triangle << QPointF(14, 12) << QPointF(28, 20) << QPointF(14, 28);
            painter.drawPolygon(triangle);
            break;
        }
        case IconKind::Pause:
            painter.drawRect(QRectF(13, 12, 4, 16));
            painter.drawRect(QRectF(21, 12, 4, 16));
            break;
        case IconKind::Stop:
            painter.drawRect(QRectF(13, 13, 14, 14));
            break;
        }
    }

private:
    IconKind icon_;
    bool selected_ = false;
};
}

RunControls::RunControls(QWidget &view, EmissionClock &clock) : QWidget(&view)
{
    setObjectName("run-controls");
    setStyleSheet("#run-controls { background: #171d2d; border-radius: 6px; }");
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    layout->setSpacing(2);
    play_ = new IconButton(IconKind::Play, this);
    stop_ = new IconButton(IconKind::Stop, this);
    play_->setObjectName("play");
    stop_->setObjectName("stop");
    stop_->setAccessibleName("Stop");
    layout->addWidget(play_);
    layout->addWidget(stop_);
    adjustSize();
    view.setMinimumSize(view.minimumSize().expandedTo(QSize(width(), height() + bottomMargin)));
    view.installEventFilter(this);
    connect(play_, &QToolButton::clicked, &clock, &EmissionClock::toggle);
    connect(stop_, &QToolButton::clicked, &clock, &EmissionClock::stop);
    connect(&clock, &EmissionClock::phaseChanged, this, &RunControls::updateState);
    updateState(clock.phase());
    reposition();
    show();
}

bool RunControls::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize)
        reposition();
    return QWidget::eventFilter(watched, event);
}

void RunControls::reposition()
{
    move((parentWidget()->width() - width()) / 2,
         std::max(0, parentWidget()->height() - height() - bottomMargin));
}

void RunControls::updateState(RunPhase phase)
{
    auto *toggle = static_cast<IconButton *>(play_);
    const bool running = phase == RunPhase::Running;
    const bool activeSession = running || phase == RunPhase::Paused;
    toggle->setIcon(running ? IconKind::Pause : IconKind::Play);
    toggle->setSelected(activeSession);
    toggle->setAccessibleName(running ? "Pause"
                             : phase == RunPhase::Paused ? "Resume"
                                                         : "Play");
    static_cast<IconButton *>(stop_)->setSelected(!activeSession);
}
