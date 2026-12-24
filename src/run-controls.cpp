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

class IconButton : public QToolButton
{
public:
    explicit IconButton(bool play, QWidget *parent) : QToolButton(parent), play_(play)
    {
        setFixedSize(40, 40);
        setFocusPolicy(Qt::NoFocus);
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
        if (play_) {
            QPolygonF triangle;
            triangle << QPointF(14, 12) << QPointF(28, 20) << QPointF(14, 28);
            painter.drawPolygon(triangle);
        } else {
            painter.drawRect(QRectF(13, 13, 14, 14));
        }
    }

private:
    bool play_;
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
    play_ = new IconButton(true, this);
    stop_ = new IconButton(false, this);
    play_->setObjectName("play");
    stop_->setObjectName("stop");
    play_->setAccessibleName("Play");
    stop_->setAccessibleName("Stop");
    layout->addWidget(play_);
    layout->addWidget(stop_);
    adjustSize();
    view.setMinimumSize(view.minimumSize().expandedTo(QSize(width(), height() + bottomMargin)));
    view.installEventFilter(this);
    connect(play_, &QToolButton::clicked, &clock, &EmissionClock::play);
    connect(stop_, &QToolButton::clicked, &clock, &EmissionClock::stop);
    connect(&clock, &EmissionClock::runningChanged, this, &RunControls::updateState);
    updateState(clock.isRunning());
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

void RunControls::updateState(bool running)
{
    static_cast<IconButton *>(play_)->setSelected(running);
    static_cast<IconButton *>(stop_)->setSelected(!running);
}
