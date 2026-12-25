// Created by GPT-6.3 Astra.
#include "emission.h"
#include "run-controls.h"
#include "space-view.h"

#include <QApplication>
#ifdef CHAOS_SESSION_PROBE
#include <QTextStream>
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    SpaceView view;
    view.setPreviewCount(readPreviewCount(CHAOS_CONFIG_PATH));
    view.setWindowTitle("Chaos");
    view.setMinimumSize(SpaceView::minimumPreviewViewSize());
    view.resize(960, 640);
    EmissionClock clock(view, readFrameHandling(CHAOS_CONFIG_PATH));
    QObject::connect(&clock, &EmissionClock::phaseChanged, &view, &SpaceView::setPhase);
    RunControls controls(view, clock);
    view.show();
#ifdef CHAOS_SESSION_PROBE
    if (app.arguments().contains(QStringLiteral("--session-probe"))) {
        const QString prefix = QStringLiteral("--session-probe-set-av=");
        for (const auto &argument : app.arguments()) {
            if (!argument.startsWith(prefix))
                continue;
            bool ok = false;
            const double value = argument.mid(prefix.size()).toDouble(&ok);
            if (ok)
                view.setAv(value);
        }
        QTextStream(stdout) << "av=" << QString::number(view.av(), 'g', 17) << '\n';
        return 0;
    }
#endif
    return app.exec();
}
