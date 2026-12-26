// Created by GPT-6.3 Astra.
#include "emission.h"
#include "run-controls.h"
#include "space-view.h"

#include <QApplication>
#include <algorithm>
#ifdef CHAOS_SESSION_PROBE
#include <QTextStream>
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QString configPath = QStringLiteral(CHAOS_CONFIG_PATH);
#ifdef CHAOS_SESSION_PROBE
    const auto arguments = app.arguments();
    const QString configPrefix = QStringLiteral("--session-probe-config=");
    for (const auto &argument : arguments) {
        if (argument.startsWith(configPrefix) && argument.size() > configPrefix.size())
            configPath = argument.mid(configPrefix.size());
    }
#endif
    SpaceView view;
    view.setPreviewCount(readPreviewCount(configPath));
    view.setResolution(readResolution(configPath));
    view.setAlternatingEnabled(readAlternatingSettings(configPath));
    view.setComplementaryDisplayEnabled(readComplementaryDisplay(configPath));
    view.setWindowTitle("Chaos");
    view.setMinimumSize(SpaceView::minimumPreviewViewSize());
    view.resize(960, 640);
    EmissionClock clock(view, readFrameHandling(configPath));
    QObject::connect(&clock, &EmissionClock::phaseChanged, &view, &SpaceView::setPhase);
    RunControls controls(view, clock);
    view.show();
#ifdef CHAOS_SESSION_PROBE
    const bool probe = arguments.contains(QStringLiteral("--session-probe"));
    const bool reportColor = arguments.contains(QStringLiteral("--session-probe-color"));
    const bool setAv = std::any_of(arguments.cbegin(), arguments.cend(), [](const QString &argument) {
        return argument.startsWith(QStringLiteral("--session-probe-set-av="));
    });
    const bool setColor = std::any_of(arguments.cbegin(), arguments.cend(), [](const QString &argument) {
        return argument.startsWith(QStringLiteral("--session-probe-set-color="));
    });
    const bool reportAlternating =
        arguments.contains(QStringLiteral("--session-probe-alternating"));
    if (probe || reportColor || setAv || setColor || reportAlternating) {
        const QString avPrefix = QStringLiteral("--session-probe-set-av=");
        const QString colorPrefix = QStringLiteral("--session-probe-set-color=");
        for (const auto &argument : arguments) {
            if (argument.startsWith(avPrefix)) {
                bool ok = false;
                const double value = argument.mid(avPrefix.size()).toDouble(&ok);
                if (ok)
                    view.setAv(value);
            } else if (argument.startsWith(colorPrefix)) {
                bool ok = false;
                const int value = argument.mid(colorPrefix.size()).toInt(&ok);
                if (ok)
                    view.setChosenColorIndex(value);
            }
        }
        QTextStream stdoutStream(stdout);
        if (probe)
            stdoutStream << "av=" << QString::number(view.av(), 'g', 17) << '\n';
        if (reportColor)
            stdoutStream << "color=" << view.chosenColorIndex() << '\n';
        if (reportAlternating) {
            stdoutStream << "alternating=" << (view.alternatingEnabled() ? "true" : "false") << '\n';
            stdoutStream << "complementary=" << (view.complementaryDisplayEnabled() ? "true" : "false")
                         << '\n';
        }
        return 0;
    }
#endif
    return app.exec();
}
