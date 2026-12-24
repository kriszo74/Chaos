// Created by GPT-6.3 Astra.
#include "emission.h"
#include "run-controls.h"
#include "space-view.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    SpaceView view;
    view.setPreviewCount(readPreviewCount(CHAOS_CONFIG_PATH));
    view.setWindowTitle("Chaos");
    view.setMinimumSize(SpaceView::minimumPreviewViewSize());
    view.resize(960, 640);
    EmissionClock clock(view, readFrameHandling(CHAOS_CONFIG_PATH));
    QObject::connect(&clock, &EmissionClock::runningChanged, &view, &SpaceView::setRunning);
    RunControls controls(view, clock);
    view.show();
    return app.exec();
}
