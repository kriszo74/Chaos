// Created by GPT-6.1 Terra.
#pragma once

#include <QWidget>

class EmissionClock;
namespace chaos::simulation {
enum class RunPhase;
}
using RunPhase = chaos::simulation::RunPhase;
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
