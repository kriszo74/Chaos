// Created by GPT-6.1 Terra.
#pragma once

#include "chaos/interaction/values.h"

#include <QWidget>

class EmissionClock;
using RunPhase = chaos::interaction::RunPhase;
class QToolButton;

class RunControls : public QWidget
{
public:
    RunControls(QWidget &view, EmissionClock &clock);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void reposition();
    void updateState(RunPhase phase);
    QToolButton *play_;
    QToolButton *stop_;
};
