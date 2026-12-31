// Created by GPT-6.3 Astra.
// Beside-executable config lookup by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "emission.h"
#include "run-controls.h"
#include "space-view.h"

#include <QApplication>
#include <QFile>
#include <algorithm>
#include <string_view>
#ifdef CHAOS_SESSION_PROBE
#include <QTextStream>
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QString configPath = QStringLiteral(CHAOS_CONFIG_PATH);
    const QString besideExecutableConfig =
        QCoreApplication::applicationDirPath() + QStringLiteral("/config.toml");
    if (QFile::exists(besideExecutableConfig))
        configPath = besideExecutableConfig;
#ifdef CHAOS_SESSION_PROBE
    const auto arguments = app.arguments();
    const QString configPrefix = QStringLiteral("--session-probe-config=");
    for (const auto &argument : arguments) {
        if (argument.startsWith(configPrefix) && argument.size() > configPrefix.size())
            configPath = argument.mid(configPrefix.size());
    }
#endif
    QFile configFile(configPath);
    QByteArray configBytes;
    bool configReadFailed = !configFile.open(QIODevice::ReadOnly | QIODevice::Text);
    if (!configReadFailed) {
        configBytes = configFile.readAll();
        configReadFailed = configFile.error() != QFile::NoError;
    }
#ifdef CHAOS_SESSION_PROBE
    // Exercise the same startup handoff when a read fails after yielding bytes.
    const QString readErrorPrefix = QStringLiteral("--session-probe-read-error-after=");
    for (const auto &argument : arguments) {
        if (!configReadFailed && argument.startsWith(readErrorPrefix)) {
            bool ok = false;
            const auto count = argument.mid(readErrorPrefix.size()).toLongLong(&ok);
            if (ok && count >= 0 && count <= configBytes.size()) {
                configBytes.truncate(count);
                configReadFailed = true;
            }
        }
    }
#endif
    SpaceView view;
    view.setWindowTitle("Chaos");
    view.setMinimumSize(SpaceView::minimumPreviewViewSize());
    view.resize(960, 640);
    auto clock = EmissionClock::open(
        view, std::string_view(configBytes.constData(), static_cast<std::size_t>(configBytes.size())),
        configReadFailed);
    if (!clock)
        return 1;
    RunControls controls(view, *clock);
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
    const bool reportStartup = arguments.contains(QStringLiteral("--session-probe-startup"));
    if (probe || reportColor || setAv || setColor || reportAlternating || reportStartup) {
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
        if (reportStartup) {
            stdoutStream << "frame_handling="
                          << (clock->handling() == FrameHandling::Slowdown ? "slowdown" : "drop")
                         << '\n';
            stdoutStream << "preview_count=" << view.previewCircles().size() << '\n';
            stdoutStream << "resolution=" << view.resolution() << '\n';
            stdoutStream << "alternating=" << (view.alternatingEnabled() ? "true" : "false") << '\n';
            stdoutStream << "complementary=" << (view.complementaryDisplayEnabled() ? "true" : "false")
                         << '\n';
        }
        return 0;
    }
#endif
    return app.exec();
}
