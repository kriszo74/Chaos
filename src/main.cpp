// Created by GPT-6.3 Astra.
#include "emission.h"
#include "space-view.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    SpaceView view;
    view.setWindowTitle("Chaos");
    view.resize(960, 640);
    EmissionClock clock(view, readFrameHandling(CHAOS_CONFIG_PATH));
    view.show();
    return app.exec();
}
