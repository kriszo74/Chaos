// Created by GPT-6.3 Astra; split by topic for story 4.1 by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "gui-test-support.h"

void sessionDriverLifecycle();
void sessionDesktopLifecycle(SpaceView &, EmissionClock &);
void sessionDriverDelayedPaintAndReadError();
void sessionDriverHeldEndpoint();
void sessionDriverReentrantCancellation();
void sessionDesktopHeldEndpoint(SpaceView &, EmissionClock &);
void sessionDriverStalePaintToken();
void sessionDesktopDraftInput(SpaceView &, EmissionClock &);
void sessionDriverStaleWakeToken();

class GuiRunLifecycleTest : public QObject
{
    Q_OBJECT

private slots:
    void sessionDriverLifecycleTest() { sessionDriverLifecycle(); }
    void sessionDriverDelayedPaintAndReadErrorTest() { sessionDriverDelayedPaintAndReadError(); }
    void sessionDriverHeldEndpointTest() { sessionDriverHeldEndpoint(); }
    void sessionDriverReentrantCancellationTest() { sessionDriverReentrantCancellation(); }
    void sessionDriverStalePaintTokenTest() { sessionDriverStalePaintToken(); }
    void sessionDriverStaleWakeTokenTest() { sessionDriverStaleWakeToken(); }
    void sessionDesktopDraftInputTest()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            const auto bytes = mode == FrameHandling::Drop ? "frame_handling = \"drop\""
                                                           : "frame_handling = \"slowdown\"";
            FixtureView view;
            auto clock = EmissionClock::open(view, bytes);
            QVERIFY(clock);
            sessionDesktopDraftInput(view, *clock);
        }
    }
    void sessionDesktopHeldEndpointTest()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            const auto bytes = mode == FrameHandling::Drop ? "frame_handling = \"drop\""
                                                           : "frame_handling = \"slowdown\"";
            FixtureView view;
            auto clock = EmissionClock::open(view, bytes);
            QVERIFY(clock);
            sessionDesktopHeldEndpoint(view, *clock);
        }
    }
    void sessionDesktopLifecycleTest()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            const auto bytes = mode == FrameHandling::Drop ? "frame_handling = \"drop\""
                                                           : "frame_handling = \"slowdown\"";
            FixtureView view;
            auto clock = EmissionClock::open(view, bytes);
            QVERIFY(clock);
            sessionDesktopLifecycle(view, *clock);
        }
    }
    void configIndependenceForColors()
    {
        const QString shippedPath = QFINDTESTDATA("../config.toml");
        QVERIFY2(!shippedPath.isEmpty(), "src/config.toml not found relative to test source");
        QFile shipped(shippedPath);
        QVERIFY(shipped.open(QIODevice::ReadOnly | QIODevice::Text));
        const QByteArray shippedBytes = shipped.readAll();
        shipped.close();
        const QString shippedText = QString::fromUtf8(shippedBytes);

        // The shipped configuration has exactly the independent non-color keys.
        QSet<QString> keys;
        for (const QString &rawLine : shippedText.split('\n')) {
            const QString line = rawLine.split('#').first().trimmed();
            if (line.isEmpty())
                continue;
            const QStringList parts = line.split('=');
            QCOMPARE(parts.size(), 2);
            QString key = parts.first().trimmed();
            if (key.size() >= 2 &&
                ((key.startsWith('"') && key.endsWith('"')) ||
                 (key.startsWith('\'') && key.endsWith('\''))))
                key = key.mid(1, key.size() - 2);
            QVERIFY(!keys.contains(key));
            keys.insert(key);
            QVERIFY(!key.contains(QStringLiteral("color"), Qt::CaseInsensitive));
            QVERIFY(!key.contains(QStringLiteral("colour"), Qt::CaseInsensitive));
            QVERIFY(!key.contains(QStringLiteral("palette"), Qt::CaseInsensitive));
        }
        const QSet<QString> expectedKeys{
            QStringLiteral("frame_handling"),
            QStringLiteral("preview_count"),
            QStringLiteral("resolution"),
            QStringLiteral("alternating_existence"),
            QStringLiteral("visible_phase_duration"),
            QStringLiteral("imperceptible_phase_duration"),
            QStringLiteral("complementary_display"),
        };
        QCOMPARE(keys, expectedKeys);
        QCOMPARE(readFrameHandling(shippedPath), FrameHandling::Drop);
        QCOMPARE(readPreviewCount(shippedPath), 4);
        QCOMPARE(readResolution(shippedPath), 2);
        QCOMPARE(readAlternatingSettings(shippedPath), true);
        QCOMPARE(readComplementaryDisplay(shippedPath), false);

        // A fresh view always starts with Turquoise/Coral defaults and no color key.
        const QColor defaultChosen(0x40, 0xE0, 0xD0);
        const QColor defaultComplementary(0xFF, 0x52, 0x63);
        FixtureView defaults;
        QCOMPARE(defaults.chosenColorIndex(), 0);
        QCOMPARE(defaults.complementaryColorIndex(), 5);
        QCOMPARE(defaults.chosenColor(), defaultChosen);
        QCOMPARE(defaults.complementaryColor(), defaultComplementary);
        QCOMPARE(defaults.jelenpontColor(), defaultChosen);

        // Session color state is retained while config-driven settings change.
        FixtureView session;
        session.setChosenColorIndex(4); // Rose chosen, Mint paired complementary
        session.setAlternatingEnabled(true);
        session.setSimulationFrame(90); // t = 1.5, complementary impulse phase
        session.setPhase(RunPhase::Running);
        const QColor sessionChosen = session.chosenColor();
        const QColor sessionComplementary = session.complementaryColor();
        QCOMPARE(sessionChosen, Colors::chosenColor(4));
        QCOMPARE(sessionComplementary, Colors::complementaryColor(4));
        QCOMPARE(session.jelenpontColor(), sessionComplementary);
        session.setSimulationFrame(30); // t = 0.5, visible impulse phase
        QCOMPARE(session.jelenpontColor(), sessionChosen);
        session.setSimulationFrame(90);

        struct ConfigCase
        {
            const char *name;
            QByteArray text;
            FrameHandling frameHandling;
            int previewCount;
            int resolution;
            bool alternating;
            bool complementaryDisplay;
        };
        const std::array<ConfigCase, 4> cases{{
            {"shipped plus color-like keys",
             shippedBytes + QByteArray("\n"
                                       "chosen_color = \"Coral\"\n"
                                       "complementary_color = \"Turquoise\"\n"
                                       "theme_color = \"#40E0D0\"\n"
                                       "color = \"#FF5263\"\n"
                                       "palette = 7\n"
                                       "color = \"#111111\"\n"),
             FrameHandling::Drop, 4, 2, true, false},
            {"unrelated valid keys plus color-like keys",
             QByteArray("frame_handling = \"slowdown\"\n"
                        "preview_count = 5\n"
                        "resolution = 10\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 1\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = true\n"
                        "color = \"#FF5263\"\n"
                        "chosen_color = \"Coral\"\n"
                        "color_resolution = 5\n"
                        "frame_handling_color = \"drop\"\n"),
             FrameHandling::Slowdown, 5, 10, true, true},
            {"unrelated invalid keys plus valid alternating and color-like keys",
             QByteArray("frame_handling = \"bogus\"\n"
                        "preview_count = 99\n"
                        "resolution = 3\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 1\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = \"maybe\"\n"
                        "color = 12\n"
                        "selected_palette_color = \"Turquoise\"\n"
                        "complementary_color = \"#40E0D0\"\n"),
             FrameHandling::Drop, 4, 1, true, false},
            {"invalid phase duration plus valid other keys and color-like keys",
             QByteArray("frame_handling = \"slowdown\"\n"
                        "preview_count = 3\n"
                        "resolution = 5\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 2\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = true\n"
                        "chosen_color = \"Coral\"\n"
                        "color = \"#FF5263\"\n"),
             FrameHandling::Slowdown, 3, 5, false, true},
        }};

        for (const ConfigCase &c : cases) {
            QVERIFY2(c.name != nullptr, "config case name");
            QTemporaryDir directory;
            QVERIFY(directory.isValid());
            QFile config(directory.filePath("config.toml"));
            QVERIFY(config.open(QIODevice::WriteOnly | QIODevice::Truncate));
            QCOMPARE(config.write(c.text), c.text.size());
            config.close();
            const QString path = config.fileName();

            QCOMPARE(readFrameHandling(path), c.frameHandling);
            QCOMPARE(readPreviewCount(path), c.previewCount);
            QCOMPARE(readResolution(path), c.resolution);
            QCOMPARE(readAlternatingSettings(path), c.alternating);
            QCOMPARE(readComplementaryDisplay(path), c.complementaryDisplay);

            // Readers never write the configuration file.
            QVERIFY(config.open(QIODevice::ReadOnly));
            QCOMPARE(config.readAll(), c.text);
            config.close();

            // A fresh view configured from reader values keeps the default pair.
            FixtureView fresh;
            fresh.setPreviewCount(readPreviewCount(path));
            fresh.setResolution(readResolution(path));
            QCOMPARE(fresh.resolution(), c.resolution);
            fresh.setAlternatingEnabled(readAlternatingSettings(path));
            fresh.setComplementaryDisplayEnabled(readComplementaryDisplay(path));
            QCOMPARE(fresh.chosenColorIndex(), 0);
            QCOMPARE(fresh.chosenColor(), defaultChosen);
            QCOMPARE(fresh.complementaryColor(), defaultComplementary);
            QCOMPARE(fresh.jelenpontColor(), defaultChosen);

            // The session pair and phase-color roles are unaffected by config keys.
            session.setPreviewCount(readPreviewCount(path));
            session.setResolution(readResolution(path));
            session.setComplementaryDisplayEnabled(readComplementaryDisplay(path));
            session.setAlternatingEnabled(readAlternatingSettings(path));
            QCOMPARE(session.chosenColor(), sessionChosen);
            QCOMPARE(session.complementaryColor(), sessionComplementary);
            QCOMPARE(session.jelenpontColor(), c.alternating ? sessionComplementary : sessionChosen);
            session.setAlternatingEnabled(true);
            session.setSimulationFrame(30);
            QCOMPARE(session.jelenpontColor(), sessionChosen);
            session.setSimulationFrame(90);
        }

        QVERIFY(shipped.open(QIODevice::ReadOnly));
        QCOMPARE(shipped.readAll(), shippedBytes);
        shipped.close();
    }
    void alternatingConfigurationAndIndependence()
    {
        // Shipped src/config.toml explicitly carries the alternating startup defaults.
        const QString shippedPath = QFINDTESTDATA("../config.toml");
        QVERIFY2(!shippedPath.isEmpty(), "src/config.toml not found relative to test source");
        QFile shipped(shippedPath);
        QVERIFY(shipped.open(QIODevice::ReadOnly | QIODevice::Text));
        const QByteArray shippedBefore = shipped.readAll();
        shipped.close();
        QMap<QString, QString> shippedValues;
        for (const auto &rawLine : QString::fromUtf8(shippedBefore).split('\n')) {
            const QString line = rawLine.split('#').first().trimmed();
            if (line.isEmpty())
                continue;
            const QStringList parts = line.split('=');
            QCOMPARE(parts.size(), 2);
            QString key = parts.first().trimmed();
            if (key.size() >= 2 &&
                ((key.startsWith('"') && key.endsWith('"')) ||
                 (key.startsWith('\'') && key.endsWith('\''))))
                key = key.mid(1, key.size() - 2);
            QVERIFY(!shippedValues.contains(key));
            shippedValues.insert(key, parts.last().trimmed());
        }
        QCOMPARE(shippedValues.value("alternating_existence"), QStringLiteral("true"));
        QCOMPARE(shippedValues.value("visible_phase_duration"), QStringLiteral("1"));
        QCOMPARE(shippedValues.value("imperceptible_phase_duration"), QStringLiteral("1"));
        QCOMPARE(shippedValues.value("complementary_display"), QStringLiteral("false"));
        QCOMPARE(readAlternatingSettings(shippedPath), true);
        QCOMPARE(readComplementaryDisplay(shippedPath), false);

        // The real application startup path reports the same shipped alternating state.
        const QString probe = QCoreApplication::applicationDirPath() + "/chaos-session-probe";
        QVERIFY2(QFile::exists(probe), qPrintable(probe));
        const auto runAlternatingProbe = [&](const QString &configPath, QByteArray &output) {
            QStringList arguments{"-platform", "offscreen", "--session-probe-alternating"};
            if (!configPath.isEmpty())
                arguments.append(QStringLiteral("--session-probe-config=") + configPath);
            QProcess process;
            process.start(probe, arguments);
            QVERIFY(process.waitForStarted(5000));
            if (!process.waitForFinished(15000)) {
                process.kill();
                process.waitForFinished();
                QFAIL("chaos-session-probe timed out");
            }
            QCOMPARE(process.exitStatus(), QProcess::NormalExit);
            QCOMPARE(process.exitCode(), 0);
            output = process.readAllStandardOutput().trimmed();
        };
        QByteArray shippedStartup;
        runAlternatingProbe(QString(), shippedStartup);
        QCOMPARE(shippedStartup, QByteArray("alternating=true\ncomplementary=false"));

        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath("config.toml");
        QFile config(path);
        const auto writeConfig = [&](const QByteArray &text) {
            QVERIFY(config.open(QIODevice::WriteOnly | QIODevice::Truncate));
            QCOMPARE(config.write(text), static_cast<qint64>(text.size()));
            config.close();
        };

        // A missing file falls back to disabled alternating/complementary and the
        // existing independent defaults for all other keys.
        QVERIFY(!config.exists());
        QCOMPARE(readFrameHandling(path), FrameHandling::Drop);
        QCOMPARE(readPreviewCount(path), 4);
        QCOMPARE(readResolution(path), 1);
        QCOMPARE(readAlternatingSettings(path), false);
        QCOMPARE(readComplementaryDisplay(path), false);

        // Startup reads every key once; editing the file afterwards does not alter the
        // running session, while a fresh startup reads the new file.
        writeConfig("frame_handling = \"slowdown\"\n"
                    "preview_count = 3\n"
                    "resolution = 5\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n"
                    "complementary_display = true\n");
        QByteArray customStartup;
        runAlternatingProbe(path, customStartup);
        QCOMPARE(customStartup, QByteArray("alternating=true\ncomplementary=true"));
        const auto openView = [&](FixtureView &view, const QByteArray &bytes) {
            return EmissionClock::open(
                view, std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
        };
        FixtureView session;
        const QByteArray customBytes = readConfigBytes(path, nullptr);
        auto clockOwner = openView(session, customBytes);
        QVERIFY(clockOwner);
        EmissionClock &clock = *clockOwner;
        QCOMPARE(session.resolution(), 5);
        QVERIFY(session.alternatingEnabled());
        QVERIFY(session.complementaryDisplayEnabled());
        QCOMPARE(session.previewCircles().size(), 3);
        session.resize(320, 240);
        session.show();
        QVERIFY(QTest::qWaitForWindowExposed(&session));
        clock.toggle();
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(session.phase(), RunPhase::Running);
        QTRY_VERIFY_WITH_TIMEOUT(session.simulationFrame() > 0, 5000);

        writeConfig("frame_handling = \"drop\"\n"
                    "preview_count = 5\n"
                    "resolution = 10\n"
                    "alternating_existence = false\n"
                    "visible_phase_duration = 2\n"
                    "imperceptible_phase_duration = 1\n"
                    "complementary_display = false\n");
        QCOMPARE(readFrameHandling(path), FrameHandling::Drop);
        QCOMPARE(readPreviewCount(path), 5);
        QCOMPARE(readResolution(path), 10);
        QCOMPARE(readAlternatingSettings(path), false);
        QCOMPARE(readComplementaryDisplay(path), false);
        QByteArray editedStartup;
        runAlternatingProbe(path, editedStartup);
        QCOMPARE(editedStartup, QByteArray("alternating=false\ncomplementary=false"));
        // No runtime reload of the already running session.
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(session.phase(), RunPhase::Running);
        QCOMPARE(session.resolution(), 5);
        QVERIFY(session.alternatingEnabled());
        QVERIFY(session.complementaryDisplayEnabled());
        QVERIFY(session.previewCircles().isEmpty());
        const qint64 runningFrame = session.simulationFrame();
        QTRY_VERIFY_WITH_TIMEOUT(session.simulationFrame() > runningFrame, 5000);
        clock.stop();
        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QCOMPARE(session.simulationFrame(), qint64(0));
        QCOMPARE(session.resolution(), 5);
        QVERIFY(session.alternatingEnabled());
        QVERIFY(session.complementaryDisplayEnabled());
        QCOMPARE(session.previewCircles().size(), 3);
        // A fresh startup applies the edited file.
        FixtureView restarted;
        const QByteArray editedBytes = readConfigBytes(path, nullptr);
        auto restartedClock = openView(restarted, editedBytes);
        QVERIFY(restartedClock);
        QCOMPARE(restarted.resolution(), 10);
        QVERIFY(!restarted.alternatingEnabled());
        QVERIFY(!restarted.complementaryDisplayEnabled());
        QCOMPARE(restarted.previewCircles().size(), 5);

        const QByteArray independentOtherKeys =
            "frame_handling = \"slowdown\"\n"
            "preview_count = 3\n"
            "resolution = 10\n"
            "complementary_display = true\n";
        const auto checkOtherKeysRemain = [&] {
            QCOMPARE(readFrameHandling(path), FrameHandling::Slowdown);
            QCOMPARE(readPreviewCount(path), 3);
            QCOMPARE(readResolution(path), 10);
            QCOMPARE(readComplementaryDisplay(path), true);
        };

        // Every invalid alternating enable or phase-duration class disables alternating
        // existence while leaving independent keys untouched.
        const QList<QByteArray> invalidAlternating{
            QByteArray(""),
            QByteArray("visible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = false\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = yes\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = 1\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = \"true\"\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = 'true'\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = True\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true trailing\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nalternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nalternating_existence = false\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 0\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = -1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 2\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 0.5\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = abc\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = nan\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = inf\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = \"1\"\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = 0\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = -1\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = 2\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = abc\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = inf\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = \"1\"\n"),
            QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
        };
        for (const QByteArray &part : invalidAlternating) {
            writeConfig(independentOtherKeys + part);
            QVERIFY2(!readAlternatingSettings(path), part.constData());
            checkOtherKeysRemain();
        }

        // Missing or malformed alternating entries leave their own keys in fallback.
        for (const QByteArray &part : {
                 QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1 extra\n"),
                 QByteArray("visible_phase_duration 1\nalternating_existence = true\nimperceptible_phase_duration = 1\n"),
                 QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration\n"),
             }) {
            writeConfig(independentOtherKeys + part);
            QCOMPARE(readAlternatingSettings(path), false);
            checkOtherKeysRemain();
        }

        // Valid alternating forms, including quoted keys, comments and malformed
        // unrelated lines, enable the fixed 1/1 schedule independently.
        for (const QByteArray &part : {
                 QByteArray("alternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\n"),
                 QByteArray("alternating_existence = true\nvisible_phase_duration = 1.0\nimperceptible_phase_duration = 1.0\n"),
                 QByteArray("# alternating\nalternating_existence = true # on\n\"visible_phase_duration\" = 1\n'imperceptible_phase_duration' = 1\n"),
                 QByteArray("  alternating_existence = true\n  visible_phase_duration = 1\n  imperceptible_phase_duration = 1\n"),
                 QByteArray("broken line without equals\nalternating_existence = true\nvisible_phase_duration = 1\nimperceptible_phase_duration = 1\nmalformed = x = y\n"),
             }) {
            writeConfig(independentOtherKeys + part);
            QCOMPARE(readAlternatingSettings(path), true);
            checkOtherKeysRemain();
        }

        // Complementary display validates independently: only exact true enables it;
        // missing, invalid, quoted, non-boolean or duplicate values fall back to false.
        const QByteArray validAlternating =
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n";
        const auto checkValidAlternatingKeysRemain = [&] {
            QCOMPARE(readFrameHandling(path), FrameHandling::Slowdown);
            QCOMPARE(readPreviewCount(path), 3);
            QCOMPARE(readResolution(path), 10);
            QCOMPARE(readAlternatingSettings(path), true);
        };
        for (const QByteArray &part : {
                 QByteArray(""),
                 QByteArray("complementary_display = false\n"),
                 QByteArray("complementary_display = True\n"),
                 QByteArray("complementary_display = \"true\"\n"),
                 QByteArray("complementary_display = 1\n"),
                 QByteArray("complementary_display = yes\n"),
                 QByteArray("complementary_display = true trailing\n"),
                 QByteArray("complementary_display = true\ncomplementary_display = true\n"),
                 QByteArray("complementary_display = false\ncomplementary_display = true\n"),
                 QByteArray("complementary_display = true\ncomplementary_display = false\n"),
                 QByteArray("complementary_display true\n"),
             }) {
            writeConfig(QByteArray("frame_handling = \"slowdown\"\n"
                                   "preview_count = 3\n"
                                   "resolution = 10\n") +
                        validAlternating + part);
            QCOMPARE(readComplementaryDisplay(path), false);
            checkValidAlternatingKeysRemain();
        }
        for (const QByteArray &part : {
                 QByteArray("complementary_display = true\n"),
                 QByteArray("  complementary_display = true # on\n"),
                 QByteArray("\"complementary_display\" = true\n"),
                 QByteArray("'complementary_display' = true\n"),
                 QByteArray("malformed line\ncomplementary_display = true\n"),
             }) {
            writeConfig(QByteArray("frame_handling = \"slowdown\"\n"
                                   "preview_count = 3\n"
                                   "resolution = 10\n") +
                        validAlternating + part);
            QCOMPARE(readComplementaryDisplay(path), true);
            checkValidAlternatingKeysRemain();
        }

        // Invalid config keys validate independently without cross-key fallback;
        // malformed lines are ignored by every reader.
        writeConfig("frame_handling = \"bogus\"\n"
                    "preview_count = 99\n"
                    "resolution = 3\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 2\n"
                    "imperceptible_phase_duration = 1\n"
                    "complementary_display = maybe\n"
                    "malformed line without equals\n"
                    "another = a = b\n");
        QCOMPARE(readFrameHandling(path), FrameHandling::Drop);
        QCOMPARE(readPreviewCount(path), 4);
        QCOMPARE(readResolution(path), 1);
        QCOMPARE(readAlternatingSettings(path), false);
        QCOMPARE(readComplementaryDisplay(path), false);

        writeConfig("frame_handling = \"slowdown\"\n"
                    "preview_count = 5\n"
                    "resolution = 5\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n"
                    "complementary_display = true\n"
                    "malformed line without equals\n");
        QCOMPARE(readFrameHandling(path), FrameHandling::Slowdown);
        QCOMPARE(readPreviewCount(path), 5);
        QCOMPARE(readResolution(path), 5);
        QCOMPARE(readAlternatingSettings(path), true);
        QCOMPARE(readComplementaryDisplay(path), true);

        // Readers never write to the config file.
        QVERIFY(config.open(QIODevice::ReadOnly));
        const QByteArray configured = config.readAll();
        config.close();
        QCOMPARE(readAlternatingSettings(path), true);
        QCOMPARE(readComplementaryDisplay(path), true);
        QVERIFY(config.open(QIODevice::ReadOnly));
        QCOMPARE(config.readAll(), configured);
        config.close();

        // The shipped file is untouched by all test operations.
        QVERIFY(shipped.open(QIODevice::ReadOnly));
        QCOMPARE(shipped.readAll(), shippedBefore);
        shipped.close();
    }
    void startupDecoderLegacyParity()
    {
        const QString shippedPath = QFINDTESTDATA("../config.toml");
        QVERIFY2(!shippedPath.isEmpty(), "src/config.toml not found relative to test source");
        QFile shipped(shippedPath);
        QVERIFY(shipped.open(QIODevice::ReadOnly | QIODevice::Text));
        const QByteArray shippedBytes = shipped.readAll();
        shipped.close();

        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath("config.toml");
        QFile config(path);
        const auto parseBytes = [](const QByteArray &bytes, bool readFailed) {
            return Session::open(
                std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())),
                readFailed);
        };
        const auto checkParity = [&](const QByteArray &bytes, bool readFailed,
                                     FrameHandling handling, int previewCount, int resolution,
                                     bool alternating, bool complementaryDisplay,
                                     const char *context) {
            const auto decoded = parseBytes(bytes, readFailed);
            QVERIFY(decoded.session.has_value());
            QVERIFY2(decoded.settings.frameHandling == handling, context);
            QCOMPARE(decoded.settings.display.previewCount, previewCount);
            QCOMPARE(decoded.settings.simulation.resolution, resolution);
            QCOMPARE(decoded.settings.simulation.alternatingExistence, alternating);
            QCOMPARE(decoded.settings.display.complementaryDisplay, complementaryDisplay);
            QCOMPARE(readFrameHandling(path), handling);
            QCOMPARE(readPreviewCount(path), previewCount);
            QCOMPARE(readResolution(path), resolution);
            QCOMPARE(readAlternatingSettings(path), alternating);
            QCOMPARE(readComplementaryDisplay(path), complementaryDisplay);
        };
        const auto writeConfig = [&](const QByteArray &bytes) {
            if (!config.open(QIODevice::WriteOnly | QIODevice::Truncate))
                return false;
            const qint64 written = config.write(bytes);
            config.close();
            if (written != static_cast<qint64>(bytes.size()))
                return false;
            if (!config.open(QIODevice::ReadOnly))
                return false;
            const bool matches = config.readAll() == bytes;
            config.close();
            return matches;
        };

        struct LegacyCase
        {
            const char *name;
            QByteArray bytes;
            FrameHandling handling;
            int previewCount;
            int resolution;
            bool alternating;
            bool complementaryDisplay;
        };
        const QList<LegacyCase> cases{
            {"shipped",
             shippedBytes,
             FrameHandling::Drop, 4, 2, true, false},
            {"valid quoted keys and comments",
             QByteArray("# comment\n"
                        "  \"frame_handling\" = \"slowdown\" # keep\n"
                        "'preview_count' = 5\n"
                        "resolution = 10\n"
                        "alternating_existence = true\n"
                        "\"visible_phase_duration\" = 1\n"
                        "'imperceptible_phase_duration' = 1\n"
                        "complementary_display = true\n"
                        "unknown_key = 7\n"
                        "malformed line without equals\n"),
             FrameHandling::Slowdown, 5, 10, true, true},
            {"numeric durations with invalid resolution 02",
             QByteArray("resolution = 02\n"
                        "preview_count = 5\n"
                        "frame_handling = \"slowdown\"\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 1.0\n"
                        "imperceptible_phase_duration = 01\n"
                        "complementary_display = true\n"),
             FrameHandling::Slowdown, 5, 1, true, true},
            {"bad duration alongside valid display and independent keys",
             QByteArray("frame_handling = \"slowdown\"\n"
                        "preview_count = 3\n"
                        "resolution = 5\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 2\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = true\n"),
             FrameHandling::Slowdown, 3, 5, false, true},
            {"malformed and unknown lines around valid settings",
             QByteArray("broken line without equals\n"
                        "another = a = b\n"
                        "resolution = 10\n"
                        "preview_count = 3\n"
                        "frame_handling = \"slowdown\"\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 1e0\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = true\n"),
             FrameHandling::Slowdown, 3, 10, true, true},
            {"duplicates affect only their own settings",
             QByteArray("frame_handling = \"slowdown\"\n"
                        "frame_handling = \"slowdown\"\n"
                        "preview_count = 3\n"
                        "preview_count = 4\n"
                        "resolution = 5\n"
                        "resolution = 10\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 1\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = true\n"
                        "complementary_display = true\n"),
             FrameHandling::Drop, 4, 1, true, false},
            {"duplicate one key leaves others valid",
             QByteArray("preview_count = 5\n"
                        "preview_count = 4\n"
                        "resolution = 5\n"
                        "frame_handling = \"slowdown\"\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = 1\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = true\n"),
             FrameHandling::Slowdown, 4, 5, true, true},
            {"single quotes accepted and quoted duration rejected",
             QByteArray("frame_handling = 'slowdown'\n"
                        "preview_count = 4\n"
                        "resolution = \"5\"\n"
                        "alternating_existence = true\n"
                        "visible_phase_duration = \"1\"\n"
                        "imperceptible_phase_duration = 1\n"
                        "complementary_display = false\n"),
             FrameHandling::Slowdown, 4, 1, false, false},
            {"CRLF and final line without newline",
             QByteArray("frame_handling = \"slowdown\"\r\n"
                        "preview_count = 5\r\n"
                        "resolution = 10\r\n"
                        "alternating_existence = true\r\n"
                        "visible_phase_duration = 1\r\n"
                        "imperceptible_phase_duration = 1\r\n"
                        "complementary_display = true"),
             FrameHandling::Slowdown, 5, 10, true, true},
            {"empty bytes",
             QByteArray(),
             FrameHandling::Drop, 4, 1, false, false},
        };
        for (const LegacyCase &c : cases) {
            QVERIFY(writeConfig(c.bytes));
            checkParity(c.bytes, false, c.handling, c.previewCount, c.resolution,
                        c.alternating, c.complementaryDisplay, c.name);
            QVERIFY(config.open(QIODevice::ReadOnly));
            QCOMPARE(config.readAll(), c.bytes);
            config.close();
        }

        // Absent and unreadable paths: all five wrappers return the decoder's
        // read-failure fallbacks.
        const QString missingPath = directory.filePath("missing.toml");
        QVERIFY(!QFile::exists(missingPath));
        const auto checkReadFailure = [&](const QString &candidate) {
            const auto decoded = parseBytes(QByteArray(), true);
            QVERIFY(decoded.session.has_value());
            QCOMPARE(decoded.settings.frameHandling, FrameHandling::Drop);
            QCOMPARE(decoded.settings.display.previewCount, 4);
            QCOMPARE(decoded.settings.simulation.resolution, 1);
            QCOMPARE(decoded.settings.simulation.alternatingExistence, false);
            QCOMPARE(decoded.settings.display.complementaryDisplay, false);
            QCOMPARE(readFrameHandling(candidate), FrameHandling::Drop);
            QCOMPARE(readPreviewCount(candidate), 4);
            QCOMPARE(readResolution(candidate), 1);
            QCOMPARE(readAlternatingSettings(candidate), false);
            QCOMPARE(readComplementaryDisplay(candidate), false);
        };
        checkReadFailure(missingPath);
        checkReadFailure(directory.path());

        // The shipped file is untouched by every parity check.
        QVERIFY(shipped.open(QIODevice::ReadOnly));
        QCOMPARE(shipped.readAll(), shippedBytes);
        shipped.close();
    }
    void startupDecoderProbeWiring()
    {
        const QString probe = QCoreApplication::applicationDirPath() + "/chaos-session-probe";
        QVERIFY2(QFile::exists(probe), qPrintable(probe));
        const auto runProbe = [&](const QStringList &extra, QByteArray &output) {
            QProcess process;
            QStringList arguments{"-platform", "offscreen"};
            arguments += extra;
            process.start(probe, arguments);
            if (!process.waitForStarted(5000))
                return false;
            if (!process.waitForFinished(15000)) {
                process.kill();
                process.waitForFinished();
                return false;
            }
            if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
                return false;
            output = process.readAllStandardOutput().trimmed();
            return true;
        };

        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath("config.toml");
        QFile config(path);
        const auto writeConfig = [&](const QByteArray &text) {
            if (!config.open(QIODevice::WriteOnly | QIODevice::Truncate))
                return false;
            const qint64 written = config.write(text);
            config.close();
            return written == static_cast<qint64>(text.size());
        };
        const QByteArray supplied =
            "frame_handling = \"slowdown\"\n"
            "preview_count = 5\n"
            "resolution = 10\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = true\n";
        QVERIFY(writeConfig(supplied));

        // The compiled shipped config applies through the same probe startup path.
        QByteArray shippedStartup;
        QVERIFY(runProbe({"--session-probe-startup"}, shippedStartup));
        QCOMPARE(shippedStartup,
                 QByteArray("frame_handling=drop\npreview_count=4\nresolution=2\n"
                            "alternating=true\ncomplementary=false"));

        // Supplied config path applies to the probe and two fresh processes
        // reset AV and palette while keeping the supplied startup settings.
        QByteArray first;
        QVERIFY(runProbe({"--session-probe", "--session-probe-color", "--session-probe-alternating",
                          "--session-probe-config=" + path, "--session-probe-set-av=7.25",
                          "--session-probe-set-color=5"},
                         first));
        QCOMPARE(first, QByteArray("av=7.25\ncolor=5\nalternating=true\ncomplementary=true"));
        QByteArray second;
        QVERIFY(runProbe({"--session-probe", "--session-probe-color", "--session-probe-alternating",
                          "--session-probe-config=" + path},
                         second));
        QCOMPARE(second, QByteArray("av=0\ncolor=0\nalternating=true\ncomplementary=true"));

        // The opt-in startup report exposes every applied startup setting.
        QByteArray suppliedStartup;
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + path},
                         suppliedStartup));
        QCOMPARE(suppliedStartup,
                 QByteArray("frame_handling=slowdown\npreview_count=5\nresolution=10\n"
                            "alternating=true\ncomplementary=true"));

        // A read failure after valid partial bytes must discard all settings.
        QByteArray partialReadFailure;
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + path,
                          "--session-probe-read-error-after=55"}, partialReadFailure));
        QCOMPARE(partialReadFailure,
                 QByteArray("frame_handling=drop\npreview_count=4\nresolution=1\n"
                            "alternating=false\ncomplementary=false"));

        // Per-key fallback through the real startup path: invalid resolution
        // does not change valid handling, preview, alternating or display.
        QVERIFY(writeConfig("resolution = 02\n"
                    "preview_count = 5\n"
                    "frame_handling = \"slowdown\"\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1.0\n"
                    "imperceptible_phase_duration = 01\n"
                    "complementary_display = true\n"));
        QByteArray independent;
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + path},
                         independent));
        QCOMPARE(independent,
                 QByteArray("frame_handling=slowdown\npreview_count=5\nresolution=1\n"
                            "alternating=true\ncomplementary=true"));

        // Invalid frame handling and preview count fall back independently.
        QVERIFY(writeConfig("frame_handling = \"bogus\"\n"
                    "preview_count = 99\n"
                    "resolution = 5\n"
                    "alternating_existence = false\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n"
                    "complementary_display = false\n"));
        QByteArray invalidKeys;
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + path},
                         invalidKeys));
        QCOMPARE(invalidKeys,
                 QByteArray("frame_handling=drop\npreview_count=4\nresolution=5\n"
                            "alternating=false\ncomplementary=false"));

        // Invalid phase duration disables alternating while complementary
        // display stays independent.
        QVERIFY(writeConfig("alternating_existence = true\n"
                    "visible_phase_duration = 2\n"
                    "imperceptible_phase_duration = 1\n"
                    "complementary_display = true\n"));
        QByteArray invalidDuration;
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + path},
                         invalidDuration));
        QCOMPARE(invalidDuration,
                 QByteArray("frame_handling=drop\npreview_count=4\nresolution=1\n"
                            "alternating=false\ncomplementary=true"));

        // Malformed lines are ignored while the valid settings still apply.
        QVERIFY(writeConfig("broken line without equals\n"
                    "malformed = a = b\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1e0\n"
                    "complementary_display = true\n"));
        QByteArray malformed;
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + path},
                         malformed));
        QCOMPARE(malformed,
                 QByteArray("frame_handling=drop\npreview_count=4\nresolution=1\n"
                            "alternating=true\ncomplementary=true"));

        // Missing supplied config path falls back to all defaults.
        const QString missingPath = directory.filePath("missing.toml");
        QVERIFY(!QFile::exists(missingPath));
        QByteArray missing;
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + missingPath},
                         missing));
        QCOMPARE(missing,
                 QByteArray("frame_handling=drop\npreview_count=4\nresolution=1\n"
                            "alternating=false\ncomplementary=false"));
    }
    void startupBesideExecutableConfig()
    {
        const QString probe = QCoreApplication::applicationDirPath() + "/chaos-session-probe";
        QVERIFY2(QFile::exists(probe), qPrintable(probe));
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString copiedProbe = directory.filePath("chaos-session-probe");
        QVERIFY(QFile::copy(probe, copiedProbe));
        QVERIFY(QFile::setPermissions(copiedProbe,
                                      QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                          QFileDevice::ExeOwner | QFileDevice::ReadGroup |
                                          QFileDevice::ExeGroup | QFileDevice::ReadOther |
                                          QFileDevice::ExeOther));

        const auto runProbe = [&](const QStringList &extra, QByteArray &output) {
            QProcess process;
            QStringList arguments{"-platform", "offscreen"};
            arguments += extra;
            process.start(copiedProbe, arguments);
            if (!process.waitForStarted(5000))
                return false;
            if (!process.waitForFinished(15000)) {
                process.kill();
                process.waitForFinished();
                return false;
            }
            if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
                return false;
            output = process.readAllStandardOutput().trimmed();
            return true;
        };
        const auto writeFile = [](const QString &filePath, const QByteArray &text) {
            QFile file(filePath);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
                return false;
            const qint64 written = file.write(text);
            file.close();
            return written == static_cast<qint64>(text.size());
        };

        const QByteArray shipped("frame_handling=drop\npreview_count=4\nresolution=2\n"
                                 "alternating=true\ncomplementary=false");
        const QByteArray defaults("frame_handling=drop\npreview_count=4\nresolution=1\n"
                                  "alternating=false\ncomplementary=false");
        const QString beside = directory.filePath("config.toml");
        QByteArray output;

        // Without a beside config, the compiled CHAOS_CONFIG_PATH still applies.
        QVERIFY(runProbe({"--session-probe-startup"}, output));
        QCOMPARE(output, shipped);

        QVERIFY(writeFile(beside,
                          "frame_handling = \"slowdown\"\n"
                          "preview_count = 5\n"
                          "resolution = 10\n"
                          "alternating_existence = true\n"
                          "visible_phase_duration = 1\n"
                          "imperceptible_phase_duration = 1\n"
                          "complementary_display = true\n"));
        QVERIFY(runProbe({"--session-probe-startup"}, output));
        QCOMPARE(output,
                 QByteArray("frame_handling=slowdown\npreview_count=5\nresolution=10\n"
                            "alternating=true\ncomplementary=true"));

        // An explicit probe config path still overrides the beside file.
        const QString other = directory.filePath("other.toml");
        QVERIFY(writeFile(other,
                          "frame_handling = \"drop\"\n"
                          "preview_count = 3\n"
                          "resolution = 5\n"
                          "complementary_display = true\n"));
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-config=" + other}, output));
        QCOMPARE(output,
                 QByteArray("frame_handling=drop\npreview_count=3\nresolution=5\n"
                            "alternating=false\ncomplementary=true"));

        // Removing the beside file falls back to the compiled config path again.
        QVERIFY(QFile::remove(beside));
        QVERIFY(runProbe({"--session-probe-startup"}, output));
        QCOMPARE(output, shipped);

        // An invalid beside file uses the existing parser defaults, not the compiled path.
        QVERIFY(writeFile(beside,
                          "frame_handling = \"bogus\"\n"
                          "preview_count = 99\n"
                          "resolution = 0\n"
                          "complementary_display = \"maybe\"\n"));
        QVERIFY(runProbe({"--session-probe-startup"}, output));
        QCOMPARE(output, defaults);

        // A read error after partial beside-file bytes keeps the existing fallback behavior.
        QVERIFY(writeFile(beside,
                          "frame_handling = \"slowdown\"\n"
                          "preview_count = 5\n"
                          "resolution = 10\n"
                          "alternating_existence = true\n"
                          "visible_phase_duration = 1\n"
                          "imperceptible_phase_duration = 1\n"
                          "complementary_display = true\n"));
        QVERIFY(runProbe({"--session-probe-startup", "--session-probe-read-error-after=20"}, output));
        QCOMPARE(output, defaults);
    }
    void stopResetsAndRetainsState()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(640, 480);
            auto clockOwner = EmissionClock::open(view, clockConfig(mode));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *play = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *popup = view.findChild<QWidget *>("source-popup");
            auto *field = view.findChild<QLineEdit *>("av-field");
            QVERIFY(play && stop && popup && field);
            const double dpr = view.devicePixelRatioF();
            const QColor background = view.frame()->background;
            const QPointF origin(view.width() / 2.0, view.height() / 2.0);

            QTest::mouseClick(&view, Qt::LeftButton, {}, origin.toPoint());
            QVERIFY(popup->isVisible());
            field->setText("0.5");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 0.5);
            const QPointF previewPoint = previewTopPoint(view, 0.5);
            const QImage stopped = view.grab().toImage();
            QVERIFY(maxGreenNear(stopped, previewPoint, dpr) > background.green() + 10);

            QTest::mouseClick(play, Qt::LeftButton);
            QVERIFY(clock.isRunning());
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 0.5);
            const QImage runningZero = view.grab().toImage();
            QVERIFY(maxGreenNear(runningZero, previewPoint, dpr) <= background.green() + 2);
            QVERIFY(runningZero != stopped);

            QTRY_VERIFY(view.simulationFrame() >= 10);
            QVERIFY(view.frame()->pointPositionWorld.x() > 0.0f);

            const auto beforeOrbit = *view.frame();
            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {80, 45});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {80, 45});
            QVERIFY(view.frame()->worldToView != beforeOrbit.worldToView);
            scroll(view, {0, 120});
            QVERIFY(view.frame()->projection != beforeOrbit.projection);

            const QPointF source = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, source.toPoint());
            QVERIFY(popup->isVisible());
            const auto running = *view.frame();
            QTest::mouseClick(stop, Qt::LeftButton);
            QVERIFY(!clock.isRunning());
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QCOMPARE(view.frame()->worldToView, running.worldToView);
            QCOMPARE(view.frame()->projection, running.projection);
            const QPointF resetPreview = previewTopPoint(view, 0.5);
            QVERIFY(maxGreenNear(view.grab().toImage(), resetPreview, dpr) > background.green() + 10);

            // Stop while already stopped still closes an open popup.
            QTest::mouseClick(&view, Qt::LeftButton, {}, origin.toPoint());
            QVERIFY(popup->isVisible());
            QTest::mouseClick(stop, Qt::LeftButton);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 0.5);

            // A new run closes the popup and hides the preview immediately.
            QTest::mouseClick(&view, Qt::LeftButton, {}, origin.toPoint());
            QVERIFY(popup->isVisible());
            QTest::mouseClick(play, Qt::LeftButton);
            QVERIFY(clock.isRunning());
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 0.5), dpr) <=
                    background.green() + 2);
            clock.stop();
        }
    }
    void delayedRendering()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile config(directory.filePath("config.toml"));
        QVERIFY(config.open(QIODevice::WriteOnly));
        QVERIFY(config.write("frame_handling = \"slowdown\"") > 0);
        config.close();

        for (auto mode : {FrameHandling::Slowdown, FrameHandling::Drop}) {
            QList<qint64> painted;
            QList<qint64> expected;
            QElapsedTimer elapsed;
            const auto wallFrame = [&] { return elapsed.nsecsElapsed() * 60 / 1'000'000'000; };
            FixtureView view;
            view.resize(320, 240);
            const auto handling = readFrameHandling(config.fileName());
            auto clockOwner = EmissionClock::open(view, clockConfig(handling));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            if (mode == FrameHandling::Slowdown) {
                // This edit only takes effect when the next clock starts.
                QVERIFY(config.open(QIODevice::WriteOnly));
                QVERIFY(config.write("frame_handling = \"drop\"") > 0);
                config.close();
                QTest::qWait(60);
                QCOMPARE(view.simulationFrame(), 0);
            }
            connect(&view, &SpaceView::framePainted, &view, [&] {
                if (painted.size() >= 4 || (!painted.isEmpty() && painted.last() == view.simulationFrame()))
                    return;
                painted.append(view.simulationFrame());
                expected.append(wallFrame());
                QTest::qSleep(55);
            });
            elapsed.start();
            clock.toggle();
            view.show();
            QTRY_COMPARE(painted.size(), 4);
            if (mode == FrameHandling::Slowdown) {
                QCOMPARE(painted, QList<qint64>({0, 1, 2, 3}));
                // Even with the event loop running, a pending frame must not be overwritten.
                view.repaint();
                view.setUpdatesEnabled(false);
                const auto pending = view.simulationFrame() + 1;
                QTRY_COMPARE(view.simulationFrame(), pending);
                QTest::qWait(60);
                QCOMPARE(view.simulationFrame(), pending);
                view.setUpdatesEnabled(true);
            } else {
                // Allow two frames of scheduling jitter, regardless of paint throughput.
                for (int i = 1; i < painted.size(); ++i) {
                    QVERIFY(painted[i] - painted[i - 1] >= 3);
                    QCOMPARE_LE(std::abs(painted[i] - expected[i]), 2);
                }
                // The artificial delay ends after the fourth paint.
                QTest::qWait(200);
                QCOMPARE_LE(std::abs(view.simulationFrame() - wallFrame()), 2);
            }
            const auto frame = view.simulationFrame();
            scroll(view, {0, 960});
            view.repaint();
            view.repaint();
            QCOMPARE(view.simulationFrame(), frame);
        }
    }
    void controlsAtMinimumSize()
    {
        for (const QSize previousMinimum : {QSize(0, 0), QSize(180, 120)}) {
            FixtureView view;
            view.setMinimumSize(previousMinimum);
            auto clockOwner = EmissionClock::open(view, clockConfig(FrameHandling::Drop));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            const QSize minimum = previousMinimum.expandedTo(QSize(controls.width(), controls.height() + 12));
            QCOMPARE(view.minimumSize(), minimum);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            view.resize(1, 1);
            QCoreApplication::processEvents();
            QCOMPARE(view.size(), minimum);
            QVERIFY(controls.isVisible());
            QVERIFY(view.rect().contains(controls.geometry()));
            QCOMPARE(controls.x(), (view.width() - controls.width()) / 2);
            QCOMPARE(controls.y() + controls.height(), view.height() - 12);
            for (auto *button : controls.findChildren<QToolButton *>()) {
                QVERIFY(button->isVisible());
                QVERIFY(controls.rect().contains(button->geometry()));
                QCOMPARE(QApplication::widgetAt(button->mapToGlobal(button->rect().center())),
                         static_cast<QWidget *>(button));
            }
        }
    }
    void runControls()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(320, 240);
            auto clockOwner = EmissionClock::open(view, clockConfig(mode));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            const auto capture = [&](const char *state) {
                const auto directory = qEnvironmentVariable("CHAOS_CAPTURE_DIR");
                if (!directory.isEmpty()) {
                    const auto name = QString("%1-%2.png")
                        .arg(mode == FrameHandling::Drop ? "drop" : "slowdown", state);
                    QVERIFY(view.grab().save(QDir(directory).filePath(name)));
                }
            };
            auto *play = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            QVERIFY(play && stop);
            QCOMPARE(controls.findChildren<QToolButton *>().size(), 2);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            QCOMPARE(controls.x(), (view.width() - controls.width()) / 2);
            QVERIFY(controls.y() + controls.height() <= view.height());
            const auto stopped = controls.grab().toImage();
            const QColor background = view.frame()->background;
            const double dpr = view.devicePixelRatioF();
            checkIndicator(*play, false);
            checkIndicator(*stop, true);
            const auto playStopped = buttonImage(*play);
            const auto stopStopped = buttonImage(*stop);
            capture("startup");
            QTest::qWait(80);
            QCOMPARE(view.simulationFrame(), 0);
            controls.hide();
            checkFixedPoint(view);
            controls.show();

            const auto initialView = *view.frame();
            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {80, 40});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {80, 40});
            QVERIFY(view.frame()->worldToView != initialView.worldToView);
            const auto beforeZoom = *view.frame();
            scroll(view, {0, 120});
            QVERIFY(view.frame()->projection != beforeZoom.projection);
            const auto adjusted = *view.frame();
            QCOMPARE(QApplication::widgetAt(play->mapToGlobal(play->rect().center())),
                     static_cast<QWidget *>(play));
            QTest::mouseClick(play, Qt::LeftButton);
            QVERIFY(clock.isRunning());
            QCOMPARE(view.frame()->worldToView, adjusted.worldToView);
            QCOMPARE(view.frame()->projection, adjusted.projection);
            checkIndicator(*play, true);
            checkIndicator(*stop, false);
            QCOMPARE(play->accessibleName(), QStringLiteral("Pause"));
            const auto runningToggle = buttonImage(*play);
            QVERIFY(runningToggle != playStopped);
            checkUnfilled(stopStopped, buttonImage(*stop));
            for (auto *button : {play, stop}) {
                button->setFocusPolicy(Qt::StrongFocus);
                button->setFocus(Qt::TabFocusReason);
                QTRY_VERIFY(button->hasFocus());
                checkIndicator(*play, true);
                checkIndicator(*stop, false);
                checkUnfilled(runningToggle, buttonImage(*play));
                checkUnfilled(stopStopped, buttonImage(*stop));
            }
            play->setFocusPolicy(Qt::NoFocus);
            stop->setFocusPolicy(Qt::NoFocus);
            QVERIFY(controls.grab().toImage() != stopped);
            QCOMPARE(view.frame()->worldToView, adjusted.worldToView);
            QTRY_VERIFY(view.simulationFrame() >= 30);
            capture("running");
            auto *timer = clock.findChild<QChronoTimer *>();
            QVERIFY(timer && timer->isActive());
            const auto timerId = timer->id();
            const auto interval = timer->interval();
            const auto remaining = timer->remainingTime();
            view.repaint();
            const auto runningBeforeZoom = *view.frame();
            scroll(view, {0, 120});
            QVERIFY(view.frame()->projection != runningBeforeZoom.projection);
            const auto runningBeforeDrag = *view.frame();
            QTest::mousePress(&view, Qt::LeftButton, {}, {30, 30});
            QTest::mouseMove(&view, {70, 50});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {70, 50});
            QVERIFY(view.frame()->worldToView != runningBeforeDrag.worldToView);
            view.repaint();
            QCOMPARE(timer->id(), timerId);
            QCOMPARE(timer->interval(), interval);
            QVERIFY(timer->remainingTime() <= remaining);
            const auto runningView = *view.frame();
            QCOMPARE(runningView.lightPositionWorld, adjusted.lightPositionWorld);
            QCOMPARE(QApplication::widgetAt(stop->mapToGlobal(stop->rect().center())),
                     static_cast<QWidget *>(stop));
            QTest::mouseClick(stop, Qt::LeftButton);
            QVERIFY(!clock.isRunning());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.frame()->worldToView, runningView.worldToView);
            QCOMPARE(view.frame()->projection, runningView.projection);
            capture("early-stop");
            QTest::qWait(80);
            QCOMPARE(view.simulationFrame(), 0);
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(view.frame()->worldToView, runningView.worldToView);
            checkIndicator(*play, false);
            checkIndicator(*stop, true);
            for (auto *button : {play, stop}) {
                button->setFocusPolicy(Qt::StrongFocus);
                button->setFocus(Qt::TabFocusReason);
                QTRY_VERIFY(button->hasFocus());
                checkIndicator(*play, false);
                checkIndicator(*stop, true);
                checkUnfilled(playStopped, buttonImage(*play));
                checkUnfilled(stopStopped, buttonImage(*stop));
            }
            play->setFocusPolicy(Qt::NoFocus);
            stop->setFocusPolicy(Qt::NoFocus);
            const auto resetView = *view.frame();
            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {60, 35});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {60, 35});
            QVERIFY(view.frame()->worldToView != resetView.worldToView);
            const auto resetDragged = *view.frame();
            scroll(view, {0, 120});
            QVERIFY(view.frame()->projection != resetDragged.projection);

            view.resize(400, 300);
            QCoreApplication::processEvents();
            QCOMPARE(controls.x(), (view.width() - controls.width()) / 2);
            QCOMPARE(controls.y() + controls.height(), view.height() - 12);
            view.setAv(0.5);
            QList<qint64> paintedFrames;
            bool injectedDelay = false;
            bool injectedOvershoot = false;
            const auto paintedConnection = connect(&view, &SpaceView::framePainted, &view, [&] {
                const auto frame = view.simulationFrame();
                if (paintedFrames.isEmpty() || paintedFrames.last() != frame) {
                    paintedFrames.append(frame);
                    if (mode == FrameHandling::Slowdown && frame > 0 && frame % 100 == 0 && frame < 600) {
                        injectedDelay = true;
                        QTest::qSleep(35);
                    }
                    if (mode == FrameHandling::Drop && !injectedOvershoot && frame >= 540 && frame < 600) {
                        injectedOvershoot = true;
                        QTest::qSleep(1500);
                    }
                }
            });
            const auto beforeStartClick = *view.frame();
            QTest::mouseClick(play, Qt::LeftButton);
            QVERIFY(clock.isRunning());
            QCOMPARE(view.frame()->worldToView, beforeStartClick.worldToView);
            QCOMPARE(view.frame()->projection, beforeStartClick.projection);
            const QPointF source = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, source.toPoint());
            auto *popup = view.findChild<QWidget *>("source-popup");
            auto *field = view.findChild<QLineEdit *>("av-field");
            auto *slider = view.findChild<QSlider *>("av-slider");
            QVERIFY(popup && field && slider && popup->isVisible());
            const QPoint popupPosition = popup->pos();
            view.repaint();
            QTRY_VERIFY_WITH_TIMEOUT(clock.phase() == RunPhase::Held, 20000);
            QTRY_VERIFY_WITH_TIMEOUT(!paintedFrames.isEmpty() && paintedFrames.last() == 600, 2000);
            disconnect(paintedConnection);
            QVERIFY(!clock.isRunning());
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), 600);
            if (mode == FrameHandling::Slowdown) {
                QVERIFY(injectedDelay);
                QCOMPARE(paintedFrames.size(), 601);
                for (int frame = 0; frame <= 600; ++frame)
                    QCOMPARE(paintedFrames[frame], frame);
            } else {
                QVERIFY(injectedOvershoot);
                QVERIFY(paintedFrames.last() == 600);
                QVERIFY(!paintedFrames.contains(550));
                QVERIFY(paintedFrames.size() < 601);
            }
            QCOMPARE(view.av(), 0.5);
            const auto heldGeometry = simulationGeometry(600, 0.5);
            QVERIFY(near(heldGeometry.sourceX, 5.0));
            QCOMPARE(heldGeometry.waves.size(), std::size_t(10));
            for (std::size_t i = 0; i < heldGeometry.waves.size(); ++i) {
                QCOMPARE(heldGeometry.waves[i].emission, qint64(i));
                QVERIFY(near(heldGeometry.waves[i].centerX, 0.5 * double(i)));
                QVERIFY(near(heldGeometry.waves[i].radius, 10.0 - double(i)));
            }
            QVERIFY(near(view.frame()->pointPositionWorld.x(), 5.0f, 1e-4f));
            QCOMPARE(view.frame()->worldToView, beforeStartClick.worldToView);
            QCOMPARE(view.frame()->projection, beforeStartClick.projection);
            QCOMPARE(view.frame()->lightPositionWorld, adjusted.lightPositionWorld);
            QCOMPARE(play->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*play, false);
            checkIndicator(*stop, true);
            QCOMPARE(controls.grab().toImage(), stopped);
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), popupPosition);
            QVERIFY(timer && !timer->isActive());
            const QImage heldImage = view.grab().toImage();
            QTest::qWait(120);
            view.repaint();
            QCOMPARE(view.simulationFrame(), 600);
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(view.grab().toImage(), heldImage);

            // AV changes while held recompute the frozen t = 10 state immediately.
            field->setText("1.5");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 1.5);
            QCOMPARE(field->text(), QStringLiteral("1.5"));
            QCOMPARE(slider->value(), 30);
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), 600);
            QVERIFY(!timer->isActive());
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), popupPosition);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), 15.0f, 1e-4f));
            const auto heldFifteen = simulationGeometry(600, 1.5);
            QCOMPARE(heldFifteen.waves.size(), std::size_t(10));
            QVERIFY(near(heldFifteen.waves.front().radius, 10.0));
            QVERIFY(near(heldFifteen.waves.front().centerX, 0.0));
            QVERIFY(near(heldFifteen.waves.back().radius, 1.0));
            QVERIFY(near(heldFifteen.waves.back().centerX, 13.5));
            QVERIFY(view.grab().toImage() != heldImage);

            // Rapid slider and field changes apply in order at unchanged t = 10.
            slider->setValue(10);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(field->text(), QStringLiteral("0.5"));
            field->setText("2");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 2.0);
            QCOMPARE(field->text(), QStringLiteral("2"));
            QCOMPARE(slider->value(), 40);
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), 600);
            QVERIFY(!timer->isActive());
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), popupPosition);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), 20.0f, 1e-4f));

            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 600);
            const double retainedAv = view.av();

            // Camera orbit and wheel zoom reproject the frozen scene without advancing time.
            const auto heldView = *view.frame();
            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {90, 55});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 55});
            QVERIFY(view.frame()->worldToView != heldView.worldToView);
            QCOMPARE(view.simulationFrame(), 600);
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.frame()->pointPositionWorld, heldView.pointPositionWorld);
            const auto afterOrbit = *view.frame();
            scroll(view, {0, 120});
            QVERIFY(view.frame()->projection != heldView.projection);
            QCOMPARE(view.simulationFrame(), 600);
            QCOMPARE(view.frame()->worldToView, afterOrbit.worldToView);
            QCOMPARE(view.frame()->pointPositionWorld, heldView.pointPositionWorld);
            QVERIFY(!timer->isActive());

            // The frozen source stays clickable and opens the fixed popup near its t = 10 projection.
            const QPointF frozenSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint heldPopupPosition = popup->pos();
            QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), heldPopupPosition);

            // Stop from held returns to the initial t = 0 state with retained AV and view.
            const auto beforeHeldStop = *view.frame();
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), retainedAv);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QVERIFY(simulationGeometry(0, retainedAv).waves.empty());
            QCOMPARE(view.frame()->worldToView, beforeHeldStop.worldToView);
            QCOMPARE(view.frame()->projection, beforeHeldStop.projection);
            QCOMPARE(play->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*play, false);
            checkIndicator(*stop, true);
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, retainedAv), dpr) >
                    background.green() + 10);
        }
    }
    void heldEndpointSceneAndPopup()
    {
        FixtureView view;
        view.resize(640, 480);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        view.setSimulationFrame(600);
        view.setPhase(RunPhase::Held);
        for (double av : {0.0, 0.5, 1.0, 2.0, 7.25}) {
            view.setAv(av);
            checkHeldGeometry(av);
            QCOMPARE(view.simulationFrame(), 600);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(av * 10.0), 1e-4f));
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), 600, av, dpr));
        }

        view.setAv(0.0);
        const QPointF originPoint = projectLogical(view, QVector3D());
        QTest::mouseClick(&view, Qt::LeftButton, {}, originPoint.toPoint());
        auto *popup = view.findChild<QWidget *>("source-popup");
        auto *field = view.findChild<QLineEdit *>("av-field");
        auto *slider = view.findChild<QSlider *>("av-slider");
        QVERIFY(popup && field && slider && popup->isVisible());
        const QPoint opened = popup->pos();

        field->setText("0.5");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), 0.5);
        QCOMPARE(view.simulationFrame(), 600);
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), opened);
        checkHeldGeometry(0.5);
        const QPointF frozenHalf = projectLogical(view, view.frame()->pointPositionWorld);
        QVERIFY(frozenHalf != originPoint);

        field->setText("1.5");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), 1.5);
        QCOMPARE(view.simulationFrame(), 600);
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), opened);
        checkHeldGeometry(1.5);

        slider->setValue(10);
        QCOMPARE(view.av(), 0.5);
        QCOMPARE(field->text(), QStringLiteral("0.5"));
        QCOMPARE(view.simulationFrame(), 600);
        QCOMPARE(popup->pos(), opened);

        field->setText("7.25");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), 7.25);
        QCOMPARE(field->text(), QStringLiteral("7.25"));
        QCOMPARE(slider->value(), 100);
        QCOMPARE(view.simulationFrame(), 600);
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), opened);
        QTest::keyClick(popup, Qt::Key_Escape);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.simulationFrame(), 600);
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 referenceScene(view.size(), 600, 7.25, dpr));

        view.setAv(0.5);
        const QPointF frozenSource = projectLogical(view, view.frame()->pointPositionWorld);
        QVERIFY(frozenSource != originPoint);
        QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
        QVERIFY(popup->isVisible());
        const QPoint reopened = popup->pos();
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(popup->geometry()));
        QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), reopened);
        QCOMPARE(view.simulationFrame(), 600);

        QTest::mouseClick(&view, Qt::LeftButton, {}, originPoint.toPoint());
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.simulationFrame(), 600);

        view.setAv(1.0);
        QCOMPARE(view.simulationFrame(), 600);
        checkHeldGeometry(1.0);
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 referenceScene(view.size(), 600, 1.0, dpr));
    }
    void newRunFromHeld()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(640, 480);
            auto clockOwner = EmissionClock::open(view, clockConfig(mode));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *toggle = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *popup = view.findChild<QWidget *>("source-popup");
            QVERIFY(toggle && stop && popup);
            const double dpr = view.devicePixelRatioF();
            const QColor background = view.frame()->background;
            QSignalSpy runStarted(&clock, &EmissionClock::runStarted);

            view.setAv(0.5);
            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {80, 40});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {80, 40});
            scroll(view, {0, 120});

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(runStarted.count(), 1);
            QTRY_VERIFY_WITH_TIMEOUT(clock.phase() == RunPhase::Held, 20000);
            QCOMPARE(view.simulationFrame(), 600);
            QCOMPARE(runStarted.count(), 1);
            QCOMPARE(view.av(), 0.5);
            QVERIFY(!popup->isVisible());
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            checkHeldGeometry(0.5);

            const QPointF frozenSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint heldPopupPosition = popup->pos();

            // Wheel zoom reprojects the frozen scene while the open popup stays fixed.
            const auto heldBeforeZoom = *view.frame();
            scroll(view, {0, -120});
            QVERIFY(view.frame()->projection != heldBeforeZoom.projection);
            QCOMPARE(view.frame()->worldToView, heldBeforeZoom.worldToView);
            QCOMPARE(view.frame()->pointPositionWorld, heldBeforeZoom.pointPositionWorld);
            QCOMPARE(view.simulationFrame(), 600);
            QCOMPARE(clock.phase(), RunPhase::Held);
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), heldPopupPosition);

            // A drag outside the popup orbits at the held endpoint and closes the popup as an outside click.
            const auto heldBeforeOrbit = *view.frame();
            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QVERIFY(!popup->isVisible());
            QTest::mouseMove(&view, {90, 55});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 55});
            QVERIFY(view.frame()->worldToView != heldBeforeOrbit.worldToView);
            QCOMPARE(view.frame()->pointPositionWorld, heldBeforeOrbit.pointPositionWorld);
            QCOMPARE(view.simulationFrame(), 600);
            QCOMPARE(clock.phase(), RunPhase::Held);

            const QPointF orbitedSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, orbitedSource.toPoint());
            QVERIFY(popup->isVisible());

            const auto heldView = *view.frame();
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(runStarted.count(), 2);
            QCOMPARE(view.simulationFrame(), 0);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(view.frame()->worldToView, heldView.worldToView);
            QCOMPARE(view.frame()->projection, heldView.projection);
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 0.5), dpr) <=
                    background.green() + 2);

            QTRY_VERIFY(view.simulationFrame() >= 5);
            QVERIFY(view.frame()->pointPositionWorld.x() > 0.0f);
            QVERIFY(near(view.frame()->pointPositionWorld.x(),
                         float(0.5 * view.simulationFrame() / double(framesPerSecond)), 1e-3f));

            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 0.5);
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 0.5), dpr) >
                    background.green() + 10);
        }
    }
    void pauseAndResumeControls()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(640, 480);
            auto clockOwner = EmissionClock::open(view, clockConfig(mode));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *toggle = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *popup = view.findChild<QWidget *>("source-popup");
            QVERIFY(toggle && stop && popup);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            QCOMPARE(stop->accessibleName(), QStringLiteral("Stop"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);

            const double dpr = view.devicePixelRatioF();
            const QColor background = view.frame()->background;
            view.setAv(0.5);
            const QPointF origin(view.width() / 2.0, view.height() / 2.0);
            QTest::mouseClick(&view, Qt::LeftButton, {}, origin.toPoint());
            QVERIFY(popup->isVisible());

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);
            const auto runningToggle = buttonImage(*toggle);
            QVERIFY(hasWhiteNear(runningToggle, {13, 20}, dpr));
            QVERIFY(hasWhiteNear(runningToggle, {17, 20}, dpr));
            QVERIFY(hasWhiteNear(runningToggle, {21, 20}, dpr));
            QVERIFY(hasWhiteNear(runningToggle, {25, 20}, dpr));
            QVERIFY(!hasWhiteNear(runningToggle, {19, 20}, dpr, 0));
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 0.5), dpr) <= background.green() + 2);

            QTRY_VERIFY(view.simulationFrame() >= 20);
            const QPointF movingSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, movingSource.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint popupPosition = popup->pos();
            const qint64 openedFrame = view.simulationFrame();
            QTRY_VERIFY(view.simulationFrame() > openedFrame + 1);
            QCOMPARE(popup->pos(), popupPosition);
            QVERIFY(popup->isVisible());
            const QPointF laterSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, laterSource.toPoint());
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), popupPosition);

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QVERIFY(!popup->isVisible());
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Resume"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);
            const qint64 pausedFrame = view.simulationFrame();
            QVERIFY(pausedFrame > 0);
            const auto pausedImage = view.grab().toImage();
            const auto pausedWorld = view.frame()->pointPositionWorld;
            const auto pausedView = *view.frame();
            const auto pausedToggle = buttonImage(*toggle);
            QVERIFY(hasWhiteNear(pausedToggle, {14, 20}, dpr));
            QVERIFY(!hasWhiteNear(pausedToggle, {21, 20}, dpr));

            QTest::qWait(120);
            view.repaint();
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(view.frame()->pointPositionWorld, pausedWorld);
            QCOMPARE(view.grab().toImage(), pausedImage);

            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {90, 55});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 55});
            QVERIFY(view.frame()->worldToView != pausedView.worldToView);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            const auto afterOrbit = *view.frame();
            scroll(view, {0, 120});
            QVERIFY(view.frame()->projection != pausedView.projection);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(view.frame()->worldToView, afterOrbit.worldToView);
            QVERIFY(view.grab().toImage() != pausedImage);

            const QPointF frozenSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint pausedPopupPosition = popup->pos();
            QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), pausedPopupPosition);

            const auto resumedView = *view.frame();
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QVERIFY(!popup->isVisible());
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);
            QVERIFY(view.simulationFrame() >= pausedFrame);
            QTRY_VERIFY(view.simulationFrame() > pausedFrame + 2);
            QCOMPARE(view.frame()->worldToView, resumedView.worldToView);
            QCOMPARE(view.frame()->projection, resumedView.projection);

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            const auto secondPausedWorld = view.frame()->pointPositionWorld;
            const QPointF secondSource = projectLogical(view, secondPausedWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, secondSource.toPoint());
            QVERIFY(popup->isVisible());
            const auto beforeStop = *view.frame();
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QCOMPARE(view.frame()->worldToView, beforeStop.worldToView);
            QCOMPARE(view.frame()->projection, beforeStop.projection);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 0.5), dpr) > background.green() + 10);
        }
    }
    void pauseNearEndpointResumeHeld()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(640, 480);
            auto clockOwner = EmissionClock::open(view, clockConfig(mode));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *toggle = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *popup = view.findChild<QWidget *>("source-popup");
            QVERIFY(toggle && stop && popup);
            const double dpr = view.devicePixelRatioF();
            view.setAv(0.5);

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 540, 15000);
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            const qint64 pausedFrame = view.simulationFrame();
            QVERIFY(pausedFrame >= 540 && pausedFrame < 600);
            const auto pausedImage = view.grab().toImage();
            const auto pausedWorld = view.frame()->pointPositionWorld;
            QTest::qWait(120);
            view.repaint();
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(view.frame()->pointPositionWorld, pausedWorld);
            QCOMPARE(view.grab().toImage(), pausedImage);

            const QPointF frozenSource = projectLogical(view, pausedWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, frozenSource.toPoint());
            QVERIFY(popup->isVisible());
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QVERIFY(!popup->isVisible());
            QTRY_VERIFY_WITH_TIMEOUT(clock.phase() == RunPhase::Held, 5000);
            QCOMPARE(view.simulationFrame(), 600);
            QVERIFY(!clock.isRunning());
            QCOMPARE(view.av(), 0.5);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), 5.0, 1e-4));
            auto *timer = clock.findChild<QChronoTimer *>();
            QVERIFY(timer && !timer->isActive());
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), 600, 0.5, dpr));
            checkHeldGeometry(0.5);

            const auto heldImage = view.grab().toImage();
            QTest::qWait(120);
            view.repaint();
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), 600);
            QVERIFY(!timer->isActive());
            QCOMPARE(view.grab().toImage(), heldImage);
        }
    }
    void recalculateAvWhileRunningAndPaused()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(960, 640);
            auto clockOwner = EmissionClock::open(view, clockConfig(mode));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *toggle = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *popup = view.findChild<QWidget *>("source-popup");
            auto *field = view.findChild<QLineEdit *>("av-field");
            auto *slider = view.findChild<QSlider *>("av-slider");
            QVERIFY(toggle && stop && popup && field && slider);

            const double dpr = view.devicePixelRatioF();
            view.setAv(0.5);
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QTRY_VERIFY(view.simulationFrame() >= 120);
            const QPointF liveSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, liveSource.toPoint());
            QVERIFY(popup->isVisible());
            const qint64 runningFrame = view.simulationFrame();
            const auto beforeChange = view.grab().toImage();
            field->setText("2");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.simulationFrame(), runningFrame);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.av(), 2.0);
            QCOMPARE(field->text(), QStringLiteral("2"));
            QCOMPARE(slider->value(), 40);
            const double runningTime = runningFrame / double(framesPerSecond);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(2.0 * runningTime), 1e-4f));
            const auto runningChanged = view.grab().toImage();
            QVERIFY(runningChanged != beforeChange);
            const QColor newPoint = colorAtLogical(runningChanged, projectLogical(view, view.frame()->pointPositionWorld), dpr);
            QVERIFY(newPoint.green() > 200 && newPoint.blue() > 200 && newPoint.red() < 100);
            const QColor oldPoint = colorAtLogical(runningChanged, projectLogical(view, QVector3D(float(0.5 * runningTime), 0, 0)), dpr);
            QVERIFY(!(oldPoint.green() > 200 && oldPoint.blue() > 200 && oldPoint.red() < 100));
            QVERIFY(popup->isVisible());
            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), runningFrame);
            const auto runningClean = view.grab().toImage();
            QCOMPARE(sceneRegion(runningClean, dpr, 80), referenceScene(view.size(), runningFrame, 2.0, dpr));

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            const qint64 pausedFrame = view.simulationFrame();
            QVERIFY(pausedFrame >= runningFrame);
            const double pausedTime = pausedFrame / double(framesPerSecond);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(2.0 * pausedTime), 1e-4f));
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), pausedFrame, 2.0, dpr));

            const QPointF sourceTwo = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, sourceTwo.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint pausedPopupPos = popup->pos();
            slider->setValue(5);
            QCOMPARE(view.av(), 0.25);
            QCOMPARE(field->text(), QStringLiteral("0.25"));
            QCOMPARE(slider->value(), 5);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), pausedPopupPos);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(0.25 * pausedTime), 1e-4f));
            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), pausedFrame, 0.25, dpr));

            const QPointF sourceQuarter = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, sourceQuarter.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint secondPopupPos = popup->pos();
            field->setText("1.5");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 1.5);
            QCOMPARE(field->text(), QStringLiteral("1.5"));
            QCOMPARE(slider->value(), 30);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), secondPopupPos);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(1.5 * pausedTime), 1e-4f));
            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), pausedFrame, 1.5, dpr));

            const QPointF sourceOneHalf = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, sourceOneHalf.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint thirdPopupPos = popup->pos();
            slider->setValue(0);
            QCOMPARE(view.av(), 0.0);
            field->setText("7.25");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 7.25);
            slider->setValue(50);
            QCOMPARE(view.av(), 2.5);
            field->setText("0.5");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(field->text(), QStringLiteral("0.5"));
            QCOMPARE(slider->value(), 10);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), thirdPopupPos);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(0.5 * pausedTime), 1e-4f));
            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), pausedFrame, 0.5, dpr));

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QVERIFY(view.simulationFrame() >= pausedFrame);
            QTRY_VERIFY(view.simulationFrame() > pausedFrame + 2);
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), 0);
        }
    }
    void previewHiddenWhileRunningAndPausedAtZero()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(500, 400);
            auto clockOwner = EmissionClock::open(view, clockConfig(mode));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *toggle = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *popup = view.findChild<QWidget *>("source-popup");
            auto *field = view.findChild<QLineEdit *>("av-field");
            auto *slider = view.findChild<QSlider *>("av-slider");
            QVERIFY(toggle && stop && popup && field && slider);
            const double dpr = view.devicePixelRatioF();
            const QColor background = view.frame()->background;
            const QPointF origin(view.width() / 2.0, view.height() / 2.0);
            view.setAv(1.0);
            const QImage stoppedPreview = view.grab().toImage();
            QVERIFY(maxGreenNear(stoppedPreview, previewTopPoint(view, 1.0), dpr) > background.green() + 10);

            clock.toggle();
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.simulationFrame(), 0);
            const QImage runningZero = view.grab().toImage();
            QVERIFY(maxGreenNear(runningZero, previewTopPoint(view, 1.0), dpr) <= background.green() + 2);
            QTest::mouseClick(&view, Qt::LeftButton, {}, origin.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint runningPopupPos = popup->pos();
            field->setText("0.5");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.simulationFrame(), 0);
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), runningPopupPos);
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QVERIFY(simulationGeometry(view.simulationFrame(), view.av()).waves.empty());
            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.grab().toImage(), runningZero);

            clock.toggle();
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), 0);
            const QImage pausedZero = view.grab().toImage();
            QVERIFY(maxGreenNear(pausedZero, previewTopPoint(view, 0.5), dpr) <= background.green() + 2);
            QTest::mouseClick(&view, Qt::LeftButton, {}, origin.toPoint());
            QVERIFY(popup->isVisible());
            const QPoint pausedPopupPos = popup->pos();
            slider->setValue(40);
            QCOMPARE(view.av(), 2.0);
            field->setText("7.25");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 7.25);
            QCOMPARE(field->text(), QStringLiteral("7.25"));
            QCOMPARE(slider->value(), 100);
            field->setText("1.25");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 1.25);
            QCOMPARE(field->text(), QStringLiteral("1.25"));
            QCOMPARE(slider->value(), 25);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), 0);
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), pausedPopupPos);
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QVERIFY(simulationGeometry(view.simulationFrame(), view.av()).waves.empty());
            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.grab().toImage(), pausedZero);
            QVERIFY(maxGreenNear(pausedZero, previewTopPoint(view, 1.25), dpr) <= background.green() + 2);

            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QVERIFY(!popup->isVisible());
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 1.25);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 1.25), dpr) > background.green() + 10);
        }
    }
    void resolutionPauseAvAndStoppedLifecycle()
    {
        const int levels[]{1, 2, 5, 10};
        constexpr int chosenIndex = 4;
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        for (int level : levels) {
            FixtureView view;
            view.resize(640, 480);
            auto clockOwner =
                openClock(view, FrameHandling::Drop, level, true, false);
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *toggle = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *sourcePopup = view.findChild<QWidget *>("source-popup");
            auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
            auto *field = view.findChild<QLineEdit *>("av-field");
            QVERIFY(toggle && stop && sourcePopup && resolutionPopup && field);
            const double dpr = view.devicePixelRatioF();
            const QColor background = view.frame()->background;

            view.setChosenColorIndex(chosenIndex);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.phase(), RunPhase::Stopped);
            QCOMPARE(view.resolution(), level);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            QCOMPARE(stop->accessibleName(), QStringLiteral("Stop"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QCOMPARE(view.previewCircles().size(), 4);
            const auto previewStopped = view.previewCircles();

            view.setAv(0.5);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(view.phase(), RunPhase::Stopped);
            checkGeometryAtFrame(0, 0.5, level);
            const auto previewHalf = view.previewCircles();
            QCOMPARE(previewHalf.size(), previewStopped.size());
            for (int i = 0; i < previewHalf.size(); ++i) {
                QVERIFY(previewHalf[i].center != previewStopped[i].center);
                QVERIFY(near(previewHalf[i].radius, previewStopped[i].radius));
            }
            view.setAv(-1.0);
            view.setAv(std::numeric_limits<double>::quiet_NaN());
            QCOMPARE(view.av(), 0.5);
            const QImage stoppedImage = view.grab().toImage();
            QVERIFY(maxGreenNear(stoppedImage, previewTopPoint(view, 0.5), dpr) >
                    background.green() + 10);
            const int stoppedOtherLevel = level == 2 ? 5 : 2;
            if (level == 1) {
                // Baseline level 1 is startup-only for a live session; cover the
                // stopped resolution switch with an un-clocked fresh-session fixture.
                FixtureView baseline;
                baseline.resize(640, 480);
                baseline.show();
                QVERIFY(QTest::qWaitForWindowExposed(&baseline));
                baseline.setChosenColorIndex(chosenIndex);
                baseline.setAlternatingEnabled(true);
                baseline.setAv(0.5);
                QCOMPARE(baseline.resolution(), 1);
                QCOMPARE(baseline.simulationFrame(), qint64(0));
                QCOMPARE(baseline.phase(), RunPhase::Stopped);
                const auto baselinePreview = baseline.previewCircles();
                QCOMPARE(baselinePreview.size(), previewHalf.size());
                for (int i = 0; i < baselinePreview.size(); ++i) {
                    QVERIFY(near(baselinePreview[i].center.x(), previewHalf[i].center.x()));
                    QVERIFY(near(baselinePreview[i].center.y(), previewHalf[i].center.y()));
                    QVERIFY(near(baselinePreview[i].radius, previewHalf[i].radius));
                }
                const QImage baselineStopped = baseline.grab().toImage();
                QVERIFY(!baselineStopped.isNull());
                baseline.setResolution(stoppedOtherLevel);
                QCOMPARE(baseline.resolution(), stoppedOtherLevel);
                QCOMPARE(baseline.simulationFrame(), qint64(0));
                QCOMPARE(baseline.phase(), RunPhase::Stopped);
                const auto previewOtherLevel = baseline.previewCircles();
                QCOMPARE(previewOtherLevel.size(), previewHalf.size());
                for (int i = 0; i < previewOtherLevel.size(); ++i) {
                    QVERIFY(near(previewOtherLevel[i].center.x(), previewHalf[i].center.x()));
                    QVERIFY(near(previewOtherLevel[i].center.y(), previewHalf[i].center.y()));
                    QVERIFY(near(previewOtherLevel[i].radius, previewHalf[i].radius));
                }
                QCOMPARE(baseline.grab().toImage(), baselineStopped);
                baseline.setResolution(1);
                QCOMPARE(baseline.resolution(), 1);
            } else {
                view.setResolution(stoppedOtherLevel);
                QCOMPARE(view.resolution(), stoppedOtherLevel);
                QCOMPARE(view.simulationFrame(), qint64(0));
                QCOMPARE(view.phase(), RunPhase::Stopped);
                const auto previewOtherLevel = view.previewCircles();
                QCOMPARE(previewOtherLevel.size(), previewHalf.size());
                for (int i = 0; i < previewOtherLevel.size(); ++i) {
                    QVERIFY(near(previewOtherLevel[i].center.x(), previewHalf[i].center.x()));
                    QVERIFY(near(previewOtherLevel[i].center.y(), previewHalf[i].center.y()));
                    QVERIFY(near(previewOtherLevel[i].radius, previewHalf[i].radius));
                }
                QCOMPARE(view.grab().toImage(), stoppedImage);
                view.setResolution(level);
                QCOMPARE(view.resolution(), level);
            }

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.phase(), RunPhase::Running);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);
            QVERIFY(view.previewCircles().isEmpty());
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 0.5), dpr) <=
                    background.green() + 2);
            QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 8, 2000);
            const QPointF runningSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, runningSource.toPoint());
            QVERIFY(sourcePopup->isVisible());
            const qint64 runningAtChange = view.simulationFrame();
            const QPoint runningPopupPos = sourcePopup->pos();
            field->setText("1.25");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 1.25);
            QCOMPARE(field->text(), QStringLiteral("1.25"));
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.phase(), RunPhase::Running);
            QVERIFY(view.simulationFrame() >= runningAtChange);
            QVERIFY(sourcePopup->isVisible());
            QCOMPARE(sourcePopup->pos(), runningPopupPos);
            QVERIFY(view.previewCircles().isEmpty());
            checkGeometryAtFrame(view.simulationFrame(), 1.25, level);
            QVERIFY(near(view.frame()->pointPositionWorld.x(),
                         float(1.25 * view.simulationFrame() / double(framesPerSecond)), 1e-3f));
            const bool runningComplementary =
                ((std::clamp<qint64>(view.simulationFrame(), 0, finalFrame) / framesPerSecond) % 2) ==
                1;
            QCOMPARE(view.jelenpontColor(), runningComplementary ? complementary : chosen);
            QCOMPARE(view.chosenColor(), chosen);
            QCOMPARE(view.complementaryColor(), complementary);
            RenderedTotals runningTotals;
            checkRenderedImpulses(simulationGeometry(view.simulationFrame(), 1.25, level), true,
                                  chosenIndex, false, &runningTotals);
            QVERIFY(runningTotals.rendered > 0);
            QCOMPARE(runningTotals.chosen, runningTotals.rendered);
            QCOMPARE(runningTotals.complementary, 0);
            field->setText("0.5");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 0.5);
            QCOMPARE(field->text(), QStringLiteral("0.5"));
            QCOMPARE(clock.phase(), RunPhase::Running);
            checkGeometryAtFrame(view.simulationFrame(), 0.5, level);
            QTest::keyClick(sourcePopup, Qt::Key_Escape);
            QVERIFY(!sourcePopup->isVisible());
            const qint64 runningReferenceFrame = view.simulationFrame();
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), runningReferenceFrame, 0.5, dpr, level, true,
                                    chosenIndex, false, RunPhase::Running));
            const QPointF restoredRunningSource =
                projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, restoredRunningSource.toPoint());
            QVERIFY(sourcePopup->isVisible());
            QTest::mouseClick(&view, Qt::RightButton, {}, {600, 80});
            QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
            const qint64 runningAtOpen = view.simulationFrame();
            QTRY_VERIFY(view.simulationFrame() > runningAtOpen);
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.phase(), RunPhase::Paused);
            QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Resume"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);

            const qint64 pausedFrame = view.simulationFrame();
            QVERIFY(pausedFrame > 0);
            const double pausedTime = pausedFrame / double(framesPerSecond);
            checkGeometryAtFrame(pausedFrame, 0.5, level);
            const bool pausedComplementary =
                ((std::clamp<qint64>(pausedFrame, 0, finalFrame) / framesPerSecond) % 2) == 1;
            const QColor pausedPhaseColor = pausedComplementary ? complementary : chosen;
            QCOMPARE(view.jelenpontColor(), pausedPhaseColor);
            QVERIFY(view.previewCircles().isEmpty());
            const auto pausedView = *view.frame();
            const QImage pausedImage = view.grab().toImage();
            QCOMPARE(sceneRegion(pausedImage, dpr, 80),
                     referenceScene(view.size(), pausedFrame, 0.5, dpr, level, true, chosenIndex,
                                    false, RunPhase::Paused));
            QTest::qWait(80);
            view.repaint();
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(view.grab().toImage(), pausedImage);

            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {90, 55});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 55});
            QVERIFY(view.frame()->worldToView != pausedView.worldToView);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            const auto afterOrbit = *view.frame();
            scroll(view, {0, 120});
            QVERIFY(view.frame()->projection != pausedView.projection);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(view.frame()->worldToView, afterOrbit.worldToView);
            const auto afterZoom = *view.frame();
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QVERIFY(view.previewCircles().isEmpty());

            const QPointF pausedSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, pausedSource.toPoint());
            QVERIFY(sourcePopup->isVisible());
            const QPoint pausedPopupPos = sourcePopup->pos();
            field->setText("2.5");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 2.5);
            QCOMPARE(field->text(), QStringLiteral("2.5"));
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(view.jelenpontColor(), pausedPhaseColor);
            QCOMPARE(view.chosenColorIndex(), chosenIndex);
            QVERIFY(sourcePopup->isVisible());
            QCOMPARE(sourcePopup->pos(), pausedPopupPos);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(2.5 * pausedTime), 1e-4f));
            checkGeometryAtFrame(pausedFrame, 2.5, level);
            RenderedTotals pausedTotals;
            checkRenderedImpulses(simulationGeometry(pausedFrame, 2.5, level), true, chosenIndex, false,
                                  &pausedTotals);
            QCOMPARE(pausedTotals.rendered, pausedTotals.chosen);
            QCOMPARE(pausedTotals.complementary, 0);
            QVERIFY(pausedTotals.rendered > 0);
            QTest::keyClick(sourcePopup, Qt::Key_Escape);
            QVERIFY(!sourcePopup->isVisible());
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QVERIFY(view.grab().toImage() != pausedImage);

            const int pausedNewLevel = level == 5 ? 10 : level == 10 ? 2 : level == 2 ? 5 : 2;
            QTest::mouseClick(&view, Qt::RightButton, {}, {620, 80});
            QVERIFY(resolutionPopup->isVisible());
            const QPoint resolutionPopupPos = resolutionPopup->pos();
            auto *segment = resolutionSegment(resolutionPopup, pausedNewLevel);
            QVERIFY(segment);
            QTest::mouseClick(segment, Qt::LeftButton);
            QCOMPARE(view.resolution(), pausedNewLevel);
            QCOMPARE(view.av(), 2.5);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.phase(), RunPhase::Paused);
            QCOMPARE(view.jelenpontColor(), pausedPhaseColor);
            QCOMPARE(view.chosenColorIndex(), chosenIndex);
            QCOMPARE(view.chosenColor(), chosen);
            QCOMPARE(view.complementaryColor(), complementary);
            QVERIFY(view.previewCircles().isEmpty());
            QVERIFY(resolutionPopup->isVisible());
            QCOMPARE(resolutionPopup->pos(), resolutionPopupPos);
            checkGeometryAtFrame(pausedFrame, 2.5, pausedNewLevel);
            RenderedTotals resTotals;
            checkRenderedImpulses(simulationGeometry(pausedFrame, 2.5, pausedNewLevel), true,
                                  chosenIndex, false, &resTotals);
            QCOMPARE(resTotals.rendered, resTotals.chosen);
            QCOMPARE(resTotals.complementary, 0);
            QVERIFY(resTotals.rendered > 0);
            QTest::keyClick(resolutionPopup, Qt::Key_Escape);
            QVERIFY(!resolutionPopup->isVisible());
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.phase(), RunPhase::Paused);
            const int activeLevel = pausedNewLevel;

            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.phase(), RunPhase::Running);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);
            QVERIFY(view.previewCircles().isEmpty());
            QVERIFY(view.simulationFrame() >= pausedFrame);
            QCOMPARE(view.frame()->worldToView, afterZoom.worldToView);
            QCOMPARE(view.frame()->projection, afterZoom.projection);
            QTRY_VERIFY(view.simulationFrame() > pausedFrame + 2);
            QCOMPARE(view.av(), 2.5);
            QCOMPARE(view.resolution(), activeLevel);
            QVERIFY(near(view.frame()->pointPositionWorld.x(),
                         float(2.5 * view.simulationFrame() / double(framesPerSecond)), 1e-3f));
            checkGeometryAtFrame(view.simulationFrame(), 2.5, activeLevel);
            RenderedTotals resumedTotals;
            checkRenderedImpulses(simulationGeometry(view.simulationFrame(), 2.5, activeLevel), true,
                                  chosenIndex, false, &resumedTotals);
            QVERIFY(resumedTotals.rendered > 0);
            QCOMPARE(resumedTotals.chosen, resumedTotals.rendered);

            const auto beforeStop = *view.frame();
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(view.av(), 2.5);
            QCOMPARE(view.resolution(), activeLevel);
            QCOMPARE(view.chosenColorIndex(), chosenIndex);
            QCOMPARE(view.chosenColor(), chosen);
            QCOMPARE(view.complementaryColor(), complementary);
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QCOMPARE(view.frame()->worldToView, beforeStop.worldToView);
            QCOMPARE(view.frame()->projection, beforeStop.projection);
            checkGeometryAtFrame(0, 2.5, activeLevel);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QCOMPARE(view.previewCircles().size(), 4);
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 2.5), dpr) >
                    background.green() + 10);

            const auto stoppedView = *view.frame();
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.phase(), RunPhase::Running);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(view.resolution(), activeLevel);
            QCOMPARE(view.av(), 2.5);
            QCOMPARE(view.chosenColorIndex(), chosenIndex);
            QVERIFY(view.previewCircles().isEmpty());
            QCOMPARE(view.frame()->worldToView, stoppedView.worldToView);
            QCOMPARE(view.frame()->projection, stoppedView.projection);
            QTRY_VERIFY(view.simulationFrame() >= 5);
            checkGeometryAtFrame(view.simulationFrame(), 2.5, activeLevel);
            QVERIFY(!simulationGeometry(view.simulationFrame(), 2.5, activeLevel).waves.empty());
            QCOMPARE(view.jelenpontColor(), chosen);
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(view.resolution(), activeLevel);
            QVERIFY(!view.previewCircles().isEmpty());

            const auto stoppedBeforeStop = *view.frame();
            QTest::mouseClick(&view, Qt::LeftButton, {}, {view.width() / 2, view.height() / 2});
            QVERIFY(sourcePopup->isVisible());
            QTest::mouseClick(&view, Qt::RightButton, {}, {600, 80});
            QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(view.av(), 2.5);
            QCOMPARE(view.resolution(), activeLevel);
            QCOMPARE(view.chosenColorIndex(), chosenIndex);
            QCOMPARE(view.frame()->worldToView, stoppedBeforeStop.worldToView);
            QCOMPARE(view.frame()->projection, stoppedBeforeStop.projection);
            QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QVERIFY(!view.previewCircles().isEmpty());
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 2.5), dpr) >
                    background.green() + 10);

            const auto pausedRestartView = *view.frame();
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QTRY_VERIFY(view.simulationFrame() >= 5);
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.phase(), RunPhase::Paused);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Resume"));
            const qint64 stopPausedFrame = view.simulationFrame();
            QVERIFY(stopPausedFrame >= 5);
            QVERIFY(view.previewCircles().isEmpty());
            const QImage stopPausedImage = view.grab().toImage();
            QTest::qWait(40);
            view.repaint();
            QCOMPARE(view.simulationFrame(), stopPausedFrame);
            QCOMPARE(view.grab().toImage(), stopPausedImage);
            QTest::mouseClick(stop, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(view.av(), 2.5);
            QCOMPARE(view.resolution(), activeLevel);
            QCOMPARE(view.chosenColorIndex(), chosenIndex);
            QCOMPARE(view.chosenColor(), chosen);
            QCOMPARE(view.complementaryColor(), complementary);
            QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
            QCOMPARE(view.frame()->worldToView, pausedRestartView.worldToView);
            QCOMPARE(view.frame()->projection, pausedRestartView.projection);
            checkGeometryAtFrame(0, 2.5, activeLevel);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QVERIFY(!view.previewCircles().isEmpty());
            QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, 2.5), dpr) >
                    background.green() + 10);
        }
    }
    void resolutionTimingModesAndLoad()
    {
        const int levels[]{1, 2, 5, 10};
        constexpr int chosenIndex = 2;
        const qint64 denseLoadFrame = 90;
        std::chrono::nanoseconds baselineDeadline{0};
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            for (int level : levels) {
                FixtureView view;
                view.resize(480, 360);
                auto clockOwner = openClock(view, mode, level, true, true);
                QVERIFY(clockOwner);
                EmissionClock &clock = *clockOwner;
                view.setChosenColorIndex(chosenIndex);
                view.setAv(0.5);
                view.show();
                QVERIFY(QTest::qWaitForWindowExposed(&view));
                auto *timer = clock.findChild<QChronoTimer *>();
                QVERIFY(timer);
                QList<qint64> painted;
                bool delayInjected = false;
                bool resolutionDropped = false;
                bool shellSetDropped = false;
                bool timerActiveAtPaint = false;
                bool firstPaintCaptured = false;
                int loadedCountAfter = -1;
                std::chrono::nanoseconds deadline{0};
                QElapsedTimer cadenceWatch;
                QObject::connect(&clock, &EmissionClock::runStarted, &view,
                                 [&cadenceWatch] { cadenceWatch.start(); });
                const auto connection = connect(&view, &SpaceView::framePainted, &view, [&] {
                    if (clock.phase() != RunPhase::Running)
                        return;
                    const qint64 frame = view.simulationFrame();
                    if (!painted.isEmpty() && painted.last() == frame)
                        return;
                    painted.append(frame);
                    if (mode == FrameHandling::Slowdown && !firstPaintCaptured) {
                        firstPaintCaptured = true;
                        timerActiveAtPaint = timer->isActive();
                        if (timerActiveAtPaint) {
                            const auto sinceStart =
                                std::chrono::nanoseconds(cadenceWatch.nsecsElapsed());
                            const auto remaining = timer->remainingTime();
                            const auto firstDeadline = std::chrono::ceil<std::chrono::nanoseconds>(
                                std::chrono::duration<qint64, std::ratio<1, framesPerSecond>>(1));
                            if (remaining > std::chrono::nanoseconds{0})
                                deadline = sinceStart + remaining;
                            else if (sinceStart >= firstDeadline)
                                deadline = firstDeadline;
                            else
                                deadline = sinceStart;
                        }
                    }
                    if (!delayInjected && frame >= denseLoadFrame) {
                        delayInjected = true;
                        loadedCountAfter = int(painted.size());
                        QTest::qSleep(120);
                    }
                    if (view.resolution() != level)
                        resolutionDropped = true;
                    if (frame > 0) {
                        const qint64 expected =
                            (qint64(level) * frame + framesPerSecond - 1) / framesPerSecond;
                        if (int(simulationGeometry(frame, view.av(), level).waves.size()) !=
                            int(expected))
                            shellSetDropped = true;
                    }
                });
                clock.toggle();
                QCOMPARE(clock.phase(), RunPhase::Running);
                QCOMPARE(view.simulationFrame(), qint64(0));
                if (mode == FrameHandling::Drop) {
                    QVERIFY(timer->isActive());
                    deadline = timer->interval();
                }
                QTRY_VERIFY_WITH_TIMEOUT(loadedCountAfter >= 0 &&
                                             int(painted.size()) > loadedCountAfter,
                                         6000);
                disconnect(connection);
                QVERIFY(delayInjected);
                if (mode == FrameHandling::Slowdown)
                    QVERIFY(timerActiveAtPaint);
                QVERIFY(deadline >= 15ms);
                QVERIFY(deadline <= 18ms);
                if (baselineDeadline == std::chrono::nanoseconds{0}) {
                    baselineDeadline = deadline;
                } else {
                    const auto difference =
                        deadline > baselineDeadline ? deadline - baselineDeadline
                                                    : baselineDeadline - deadline;
                    QVERIFY(difference <= 3ms);
                }
                QVERIFY(!resolutionDropped);
                QVERIFY(!shellSetDropped);
                QCOMPARE(view.resolution(), level);
                if (mode == FrameHandling::Slowdown) {
                    QCOMPARE(painted.front(), qint64(0));
                    for (int i = 1; i < painted.size(); ++i)
                        QCOMPARE(painted[i], painted[i - 1] + 1);
                } else {
                    bool skipped = false;
                    for (int i = 1; i < painted.size(); ++i)
                        if (painted[i] - painted[i - 1] > 1)
                            skipped = true;
                    QVERIFY(skipped);
                }
                if (clock.phase() == RunPhase::Running)
                    clock.toggle();
                QCOMPARE(clock.phase(), RunPhase::Paused);
                const qint64 loadedFrame = view.simulationFrame();
                QVERIFY(loadedFrame >= denseLoadFrame);
                QCOMPARE(view.resolution(), level);
                checkGeometryAtFrame(loadedFrame, 0.5, level);
                const auto loadedGeometry = simulationGeometry(loadedFrame, 0.5, level);
                QVERIFY(int(loadedGeometry.waves.size()) >= level);
                RenderedTotals loadedTotals;
                checkRenderedImpulses(loadedGeometry, true, chosenIndex, true, &loadedTotals);
                QCOMPARE(loadedTotals.rendered, int(loadedGeometry.waves.size()));
                QCOMPARE(loadedTotals.chosen + loadedTotals.complementary, loadedTotals.rendered);
                QCOMPARE(sceneRegion(view.grab().toImage(), view.devicePixelRatioF(), 80),
                         referenceScene(view.size(), loadedFrame, 0.5, view.devicePixelRatioF(),
                                        level, true, chosenIndex, true, RunPhase::Paused));
                clock.stop();
                QCOMPARE(clock.phase(), RunPhase::Stopped);
                QCOMPARE(view.simulationFrame(), qint64(0));
                QCOMPARE(view.resolution(), level);
            }
        }
    }
    void alternatingTimingModes()
    {
        const int levels[]{1, 2, 5, 10};
        constexpr int chosenIndex = 4; // Rose chosen, Mint paired complementary
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        QVERIFY(chosen != complementary);
        const auto frameDeadline = [](qint64 frame) {
            return std::chrono::nanoseconds(
                (frame * 1'000'000'000 + framesPerSecond - 1) / framesPerSecond);
        };

        // Drop skips elapsed timing slots while Slowdown displays frame-by-frame, but
        // both converge on the same simulation frame and hold the exact endpoint.
        const auto openSession = [](FrameHandling handling) {
            auto opened = Session::open(clockConfig(handling), false);
            return std::move(*opened.session);
        };
        {
            Session drop = openSession(FrameHandling::Drop);
            const auto started = drop.dispatch(SessionInput::toggle(), 0ns);
            QVERIFY(started.effects.wakeToken.has_value());
            drop.wake(*started.effects.wakeToken, std::chrono::seconds(1));
            QCOMPARE(drop.view().snapshot.frame, qint64(60));

            Session slowStep = openSession(FrameHandling::Slowdown);
            const auto slowStarted = slowStep.dispatch(SessionInput::toggle(), 0ns);
            QVERIFY(slowStarted.effects.paintToken.has_value());
            const auto slowArmed = slowStep.painted(*slowStarted.effects.paintToken, 0ns);
            QVERIFY(slowArmed.wakeToken.has_value());
            slowStep.wake(*slowArmed.wakeToken, std::chrono::seconds(1));
            QCOMPARE(slowStep.view().snapshot.frame, qint64(1));

            Session slow = openSession(FrameHandling::Slowdown);
            const auto slowStart = slow.dispatch(SessionInput::toggle(), 0ns);
            SessionEffects slowEffects = slow.painted(*slowStart.effects.paintToken, 0ns);
            for (qint64 frame = 1; frame <= 60; ++frame) {
                const auto due = slow.wake(*slowEffects.wakeToken, frameDeadline(frame));
                QCOMPARE(slow.view().snapshot.frame, frame);
                slowEffects = slow.painted(*due.paintToken, frameDeadline(frame));
            }
            QCOMPARE(slow.view().snapshot.frame, drop.view().snapshot.frame);
        }
        {
            Session dropHeld = openSession(FrameHandling::Drop);
            const auto started = dropHeld.dispatch(SessionInput::toggle(), 0ns);
            dropHeld.wake(*started.effects.wakeToken, std::chrono::seconds(12));
            QCOMPARE(dropHeld.view().snapshot.frame, finalFrame);
            QCOMPARE(dropHeld.view().snapshot.phase, RunPhase::Held);

            Session slowHeld = openSession(FrameHandling::Slowdown);
            const auto slowStarted = slowHeld.dispatch(SessionInput::toggle(), 0ns);
            SessionEffects effects = slowHeld.painted(*slowStarted.effects.paintToken, 0ns);
            auto lastWakeToken = effects.wakeToken;
            for (qint64 frame = 1; frame <= finalFrame; ++frame) {
                lastWakeToken = effects.wakeToken;
                const auto due = slowHeld.wake(*effects.wakeToken, frameDeadline(frame));
                QCOMPARE(slowHeld.view().snapshot.frame, frame);
                if (frame == finalFrame) {
                    QCOMPARE(slowHeld.view().snapshot.phase, RunPhase::Held);
                    const auto stale = slowHeld.wake(*lastWakeToken, std::chrono::seconds(20));
                    QVERIFY(!stale.requestRepaint);
                } else {
                    effects = slowHeld.painted(*due.paintToken, frameDeadline(frame));
                }
            }
            QCOMPARE(slowHeld.view().snapshot.frame, finalFrame);
        }

        // The schedule and cadence at a simulation frame are identical whichever timing
        // mode delivered that frame; animation depends only on simulation time.
        const qint64 timingFrames[]{0, 30, 59, 60, 61, 90, 119, 120, 180, 300, 599, 600};
        for (int level : levels) {
            for (qint64 frame : timingFrames) {
                for (double av : {0.0, 0.5, 1.0, 2.0}) {
                    checkGeometryAtFrame(frame, av, level);
                    const auto geometry = simulationGeometry(frame, av, level);
                    RenderedTotals off;
                    RenderedTotals on;
                    checkRenderedImpulses(geometry, true, chosenIndex, false, &off);
                    checkRenderedImpulses(geometry, true, chosenIndex, true, &on);
                    QCOMPARE(off.rendered, off.chosen);
                    QCOMPARE(off.complementary, 0);
                    QCOMPARE(on.rendered, int(geometry.waves.size()));
                    QCOMPARE(on.chosen + on.complementary, on.rendered);
                    if (frame == finalFrame) {
                        QCOMPARE(int(geometry.waves.size()), 10 * level);
                        QCOMPARE(off.rendered, 5 * (level + 1));
                        QCOMPARE(on.chosen, 5 * level);
                        QCOMPARE(on.complementary, 5 * level);
                    }
                }
            }
        }

        // One bounded real-clock scenario per timing mode with alternating existence
        // enabled; both cross the t = 1 phase boundary and advance in simulation time.
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(360, 280);
            auto clockOwner = openClock(view, mode, 2, true, false);
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            view.setChosenColorIndex(chosenIndex);
            view.setAv(0.5);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const double dpr = view.devicePixelRatioF();
            const int effectiveLevel = view.resolution();
            auto *timer = clock.findChild<QChronoTimer *>();
            QVERIFY(timer);

            QList<qint64> paintedFrames;
            bool previewLeaked = false;
            bool phaseColorMismatch = false;
            bool frameWentBackwards = false;
            const auto connection = connect(&view, &SpaceView::framePainted, &view, [&] {
                if (clock.phase() != RunPhase::Running)
                    return;
                const qint64 frame = view.simulationFrame();
                if (!paintedFrames.isEmpty() && paintedFrames.last() == frame)
                    return;
                if (!paintedFrames.isEmpty() && frame < paintedFrames.last())
                    frameWentBackwards = true;
                paintedFrames.append(frame);
                const qint64 bounded = std::clamp<qint64>(frame, 0, finalFrame);
                const bool complementaryPhase = ((bounded / framesPerSecond) % 2) == 1;
                const QColor expected = complementaryPhase ? complementary : chosen;
                if (view.jelenpontColor() != expected)
                    phaseColorMismatch = true;
                if (!view.previewCircles().isEmpty())
                    previewLeaked = true;
            });
            clock.toggle();
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.phase(), RunPhase::Running);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QVERIFY(view.previewCircles().isEmpty());
            QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 61, 10000);
            clock.toggle();
            QCOMPARE(clock.phase(), RunPhase::Paused);
            QCOMPARE(view.phase(), RunPhase::Paused);
            disconnect(connection);
            QVERIFY(!paintedFrames.isEmpty());
            QVERIFY(!previewLeaked);
            QVERIFY(!phaseColorMismatch);
            QVERIFY(!frameWentBackwards);

            const qint64 pausedFrame = view.simulationFrame();
            QVERIFY(pausedFrame >= 61 && pausedFrame < finalFrame);
            const bool pausedComplementary =
                ((std::clamp<qint64>(pausedFrame, 0, finalFrame) / framesPerSecond) % 2) == 1;
            QCOMPARE(view.jelenpontColor(), pausedComplementary ? complementary : chosen);
            QCOMPARE(view.chosenColor(), chosen);
            QCOMPARE(view.complementaryColor(), complementary);
            QCOMPARE(view.resolution(), effectiveLevel);
            QVERIFY(view.alternatingEnabled());
            QVERIFY(!view.complementaryDisplayEnabled());
            QVERIFY(view.previewCircles().isEmpty());
            checkGeometryAtFrame(pausedFrame, 0.5, effectiveLevel);
            RenderedTotals pausedTotals;
            checkRenderedImpulses(simulationGeometry(pausedFrame, 0.5, effectiveLevel), true,
                                  chosenIndex, false, &pausedTotals);
            QVERIFY(pausedTotals.rendered > 0);
            QCOMPARE(pausedTotals.chosen, pausedTotals.rendered);
            QCOMPARE(pausedTotals.complementary, 0);

            // Every actually displayed frame followed the pure simulation-time schedule
            // and impulse cadence/routing at the view's effective resolution.
            for (qint64 frame : paintedFrames) {
                QVERIFY(frame >= 0 && frame <= pausedFrame);
                checkGeometryAtFrame(frame, 0.5, effectiveLevel);
                RenderedTotals paintedTotals;
                checkRenderedImpulses(simulationGeometry(frame, 0.5, effectiveLevel), true,
                                      chosenIndex, false, &paintedTotals);
                QVERIFY(paintedTotals.rendered > 0 || frame == 0);
                QCOMPARE(paintedTotals.chosen, paintedTotals.rendered);
                QCOMPARE(paintedTotals.complementary, 0);
            }

            // Paused freezes time and the alternating phase; the rendered scene matches
            // the reference state at that frozen frame.
            const QImage pausedImage = view.grab().toImage();
            QTest::qWait(60);
            view.repaint();
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QCOMPARE(view.phase(), RunPhase::Paused);
            QCOMPARE(view.grab().toImage(), pausedImage);
            QCOMPARE(sceneRegion(pausedImage, dpr, 80),
                     referenceScene(view.size(), pausedFrame, 0.5, dpr, effectiveLevel, true,
                                    chosenIndex, false, RunPhase::Paused));

            // Resume continues from the frozen time and phase, then Stop restarts the
            // alternating schedule at the visible t = 0 start with the preview restored.
            clock.toggle();
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.phase(), RunPhase::Running);
            QCOMPARE(view.simulationFrame(), pausedFrame);
            QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() > pausedFrame, 5000);
            clock.toggle();
            QCOMPARE(clock.phase(), RunPhase::Paused);
            const qint64 resumedPausedFrame = view.simulationFrame();
            QVERIFY(resumedPausedFrame > pausedFrame);
            checkGeometryAtFrame(resumedPausedFrame, 0.5, effectiveLevel);
            RenderedTotals resumedTotals;
            checkRenderedImpulses(simulationGeometry(resumedPausedFrame, 0.5, effectiveLevel), true,
                                  chosenIndex, false, &resumedTotals);
            QCOMPARE(resumedTotals.chosen, resumedTotals.rendered);
            QCOMPARE(resumedTotals.complementary, 0);

            clock.stop();
            QCOMPARE(clock.phase(), RunPhase::Stopped);
            QCOMPARE(view.phase(), RunPhase::Stopped);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(view.jelenpontColor(), chosen);
            QVERIFY(view.alternatingEnabled());
            QVERIFY(!view.previewCircles().isEmpty());
            QVERIFY(!timer->isActive());
        }
    }
    void resolutionFullRunLoadAndHeldLifecycle()
    {
        constexpr int resolution = 10;
        constexpr int chosenIndex = 3;
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const double initialAv = 0.5;
        const double changedAv = 0.25;
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            FixtureView view;
            view.resize(640, 480);
            auto clockOwner = openClock(view, mode, resolution, true, false);
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *toggle = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            auto *sourcePopup = view.findChild<QWidget *>("source-popup");
            auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
            auto *field = view.findChild<QLineEdit *>("av-field");
            QVERIFY(toggle && stop && sourcePopup && resolutionPopup && field);
            const double dpr = view.devicePixelRatioF();
            const QColor background = view.frame()->background;
            view.setChosenColorIndex(chosenIndex);
            view.setAv(initialAv);
            auto *timer = clock.findChild<QChronoTimer *>();
            QVERIFY(timer);

            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            QCOMPARE(stop->accessibleName(), QStringLiteral("Stop"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QCOMPARE(view.previewCircles().size(), 4);

            QList<qint64> paintedFrames;
            bool injectedDelay = false;
            bool injectedOvershoot = false;
            qint64 overshootTriggerFrame = -1;
            bool resolutionDropped = false;
            bool record = false;
            const auto paintedConnection = connect(&view, &SpaceView::framePainted, &view, [&] {
                if (!record)
                    return;
                const qint64 frame = view.simulationFrame();
                if (paintedFrames.isEmpty() || paintedFrames.last() != frame) {
                    paintedFrames.append(frame);
                    if (view.resolution() != resolution)
                        resolutionDropped = true;
                    if (frame > 0 && frame < finalFrame) {
                        const qint64 expected =
                            (qint64(resolution) * frame + framesPerSecond - 1) / framesPerSecond;
                        if (int(simulationGeometry(frame, view.av(), resolution).waves.size()) !=
                            int(expected))
                            resolutionDropped = true;
                    }
                    if (mode == FrameHandling::Slowdown && frame > 0 && frame % 100 == 0 &&
                        frame < finalFrame) {
                        injectedDelay = true;
                        QTest::qSleep(35);
                    }
                    if (mode == FrameHandling::Drop && !injectedOvershoot && frame >= 540 &&
                        frame < finalFrame) {
                        injectedOvershoot = true;
                        overshootTriggerFrame = frame;
                        QTest::qSleep(1500);
                    }
                }
            });
            QElapsedTimer wall;
            record = true;
            wall.start();
            QTest::mouseClick(toggle, Qt::LeftButton);
            QCOMPARE(clock.phase(), RunPhase::Running);
            QCOMPARE(view.phase(), RunPhase::Running);
            QCOMPARE(view.simulationFrame(), qint64(0));
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
            checkIndicator(*toggle, true);
            checkIndicator(*stop, false);
            QVERIFY(view.previewCircles().isEmpty());

            QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 180 &&
                                         (mode == FrameHandling::Drop || injectedDelay),
                                     15000);
            QCOMPARE(view.resolution(), resolution);
            const qint64 denseFrame = view.simulationFrame();
            const auto denseGeometry = simulationGeometry(denseFrame, initialAv, resolution);
            QVERIFY(!denseGeometry.waves.empty());
            RenderedTotals denseTotals;
            checkRenderedImpulses(denseGeometry, true, chosenIndex, false, &denseTotals);
            QCOMPARE(denseTotals.rendered, denseTotals.chosen);
            QVERIFY(denseTotals.rendered > 0);
            QCOMPARE(denseTotals.complementary, 0);
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), denseFrame, initialAv, dpr, resolution, true,
                                    chosenIndex, false, RunPhase::Running));
            const QPointF liveSource = projectLogical(view, view.frame()->pointPositionWorld);
            QTest::mouseClick(&view, Qt::LeftButton, {}, liveSource.toPoint());
            QVERIFY(sourcePopup->isVisible());
            QTest::mouseClick(&view, Qt::RightButton, {}, {view.width() - 30, 60});
            QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
            const QPoint sourcePopupPosition = sourcePopup->pos();
            const QPoint resolutionPopupPosition = resolutionPopup->pos();

            QTRY_VERIFY_WITH_TIMEOUT(clock.phase() == RunPhase::Held, 30000);
            QTRY_VERIFY_WITH_TIMEOUT(!paintedFrames.isEmpty() &&
                                         paintedFrames.last() == finalFrame,
                                     2000);
            disconnect(paintedConnection);
            record = false;
            const qint64 elapsedMs = wall.elapsed();
            QVERIFY(!clock.isRunning());
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), qint64(finalFrame));
            QVERIFY(!resolutionDropped);
            QCOMPARE(view.resolution(), resolution);
            QCOMPARE(view.av(), initialAv);
            if (mode == FrameHandling::Slowdown) {
                QVERIFY(injectedDelay);
                QVERIFY(elapsedMs > 10'000);
                QCOMPARE(paintedFrames.size(), 601);
                for (int frame = 0; frame <= finalFrame; ++frame)
                    QCOMPARE(paintedFrames[frame], qint64(frame));
            } else {
                QVERIFY(injectedOvershoot);
                QVERIFY(overshootTriggerFrame >= 540 && overshootTriggerFrame < finalFrame);
                QVERIFY(paintedFrames.last() == finalFrame);
                for (qint64 paintedFrame : paintedFrames)
                    QVERIFY(paintedFrame <= overshootTriggerFrame || paintedFrame == finalFrame);
                QVERIFY(paintedFrames.size() < 601);
            }

            checkHeldGeometry(initialAv, resolution);
            const auto heldGeometry = simulationGeometry(600, initialAv, resolution);
            QCOMPARE(int(heldGeometry.waves.size()), 100);
            RenderedTotals heldTotals;
            checkRenderedImpulses(heldGeometry, true, chosenIndex, false, &heldTotals);
            QCOMPARE(heldTotals.rendered, 5 * (resolution + 1));
            QCOMPARE(heldTotals.rendered, 55);
            QCOMPARE(heldTotals.chosen, 55);
            QCOMPARE(heldTotals.complementary, 0);
            QCOMPARE(view.jelenpontColor(), chosen);
            QVERIFY(view.previewCircles().isEmpty());
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(initialAv * 10.0), 1e-4f));
            QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
            QCOMPARE(sourcePopup->pos(), sourcePopupPosition);
            QCOMPARE(resolutionPopup->pos(), resolutionPopupPosition);
            QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
            QCOMPARE(stop->accessibleName(), QStringLiteral("Stop"));
            checkIndicator(*toggle, false);
            checkIndicator(*stop, true);
            QVERIFY(!timer->isActive());
            const QImage heldImage = view.grab().toImage();
            QTest::qWait(120);
            view.repaint();
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), qint64(600));
            QVERIFY(!timer->isActive());
            QCOMPARE(view.grab().toImage(), heldImage);

            field->setText("0.25");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), changedAv);
            QCOMPARE(field->text(), QStringLiteral("0.25"));
            QCOMPARE(clock.phase(), RunPhase::Held);
            QCOMPARE(view.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), qint64(600));
            QCOMPARE(view.resolution(), resolution);
            QCOMPARE(view.chosenColorIndex(), chosenIndex);
            QCOMPARE(view.jelenpontColor(), chosen);
            QVERIFY(view.previewCircles().isEmpty());
            QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
            QCOMPARE(sourcePopup->pos(), sourcePopupPosition);
            QCOMPARE(resolutionPopup->pos(), resolutionPopupPosition);
            QVERIFY(!timer->isActive());
            checkHeldGeometry(changedAv, resolution);
            const auto changedGeometry = simulationGeometry(600, changedAv, resolution);
            QCOMPARE(int(changedGeometry.waves.size()), 100);
            RenderedTotals changedTotals;
            checkRenderedImpulses(changedGeometry, true, chosenIndex, false, &changedTotals);
            QCOMPARE(changedTotals.rendered, 55);
            QCOMPARE(changedTotals.chosen, 55);
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(changedAv * 10.0), 1e-4f));

            auto *segment5 = resolutionSegment(resolutionPopup, 5);
            auto *segment10 = resolutionSegment(resolutionPopup, 10);
            QVERIFY(segment5 && segment10);
            QTest::mouseClick(segment5, Qt::LeftButton);
            QCOMPARE(view.resolution(), 5);
            QCOMPARE(view.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), qint64(600));
            QCOMPARE(view.av(), changedAv);
            QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
            QCOMPARE(sourcePopup->pos(), sourcePopupPosition);
            QCOMPARE(resolutionPopup->pos(), resolutionPopupPosition);
            checkHeldGeometry(changedAv, 5);
            const auto resolutionFive = simulationGeometry(600, changedAv, 5);
            QCOMPARE(int(resolutionFive.waves.size()), 50);
            RenderedTotals fiveTotals;
            checkRenderedImpulses(resolutionFive, true, chosenIndex, false, &fiveTotals);
            QCOMPARE(fiveTotals.rendered, 30);
            QCOMPARE(fiveTotals.chosen, 30);
            QVERIFY(view.previewCircles().isEmpty());
            QTest::mouseClick(segment10, Qt::LeftButton);
            QCOMPARE(view.resolution(), 10);
            QCOMPARE(view.phase(), RunPhase::Held);
            QCOMPARE(view.simulationFrame(), qint64(600));
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(changedAv * 10.0), 1e-4f));
            checkHeldGeometry(changedAv, 10);
            RenderedTotals backTotals;
            checkRenderedImpulses(changedGeometry, true, chosenIndex, false, &backTotals);
            QCOMPARE(backTotals.rendered, 55);
            QCOMPARE(backTotals.chosen, 55);
            QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
            QCOMPARE(sourcePopup->pos(), sourcePopupPosition);
            QCOMPARE(resolutionPopup->pos(), resolutionPopupPosition);

            QTest::keyClick(resolutionPopup, Qt::Key_Escape);
            QVERIFY(!resolutionPopup->isVisible());
            QVERIFY(sourcePopup->isVisible());
            QTest::keyClick(sourcePopup, Qt::Key_Escape);
            QVERIFY(!sourcePopup->isVisible());
            QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                     referenceScene(view.size(), 600, changedAv, dpr, resolution, true,
                                    chosenIndex, false, RunPhase::Held));

            const int exitResolution = mode == FrameHandling::Drop ? 2 : 5;
            if (mode == FrameHandling::Drop) {
                QTest::mouseClick(&view, Qt::LeftButton, {},
                                  projectLogical(view, view.frame()->pointPositionWorld).toPoint());
                QVERIFY(sourcePopup->isVisible());
                QTest::mouseClick(&view, Qt::RightButton, {}, {view.width() - 30, 60});
                QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
                auto *exitSegment = resolutionSegment(resolutionPopup, exitResolution);
                QVERIFY(exitSegment);
                const QPoint exitSourcePopupPos = sourcePopup->pos();
                const QPoint exitResolutionPopupPos = resolutionPopup->pos();
                QTest::mouseClick(exitSegment, Qt::LeftButton);
                QCOMPARE(view.resolution(), exitResolution);
                QCOMPARE(view.phase(), RunPhase::Held);
                QCOMPARE(view.simulationFrame(), qint64(finalFrame));
                checkHeldGeometry(changedAv, exitResolution);
                RenderedTotals exitTotals;
                checkRenderedImpulses(simulationGeometry(finalFrame, changedAv, exitResolution),
                                      true, chosenIndex, false, &exitTotals);
                QCOMPARE(exitTotals.rendered, 5 * (exitResolution + 1));
                QCOMPARE(exitTotals.chosen, exitTotals.rendered);
                QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
                QCOMPARE(sourcePopup->pos(), exitSourcePopupPos);
                QCOMPARE(resolutionPopup->pos(), exitResolutionPopupPos);
                const auto heldView = *view.frame();
                QTest::mouseClick(toggle, Qt::LeftButton);
                QCOMPARE(clock.phase(), RunPhase::Running);
                QCOMPARE(view.phase(), RunPhase::Running);
                QCOMPARE(view.simulationFrame(), qint64(0));
                QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
                QCOMPARE(view.resolution(), exitResolution);
                QCOMPARE(view.av(), changedAv);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QCOMPARE(view.frame()->worldToView, heldView.worldToView);
                QCOMPARE(view.frame()->projection, heldView.projection);
                QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
                QVERIFY(view.previewCircles().isEmpty());
                QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
                checkIndicator(*toggle, true);
                checkIndicator(*stop, false);
                QTRY_VERIFY(view.simulationFrame() >= 10);
                checkGeometryAtFrame(view.simulationFrame(), changedAv, exitResolution);
                RenderedTotals earlyTotals;
                checkRenderedImpulses(simulationGeometry(view.simulationFrame(), changedAv,
                                                         exitResolution),
                                      true, chosenIndex, false, &earlyTotals);
                QVERIFY(earlyTotals.rendered > 0);
                QTest::mouseClick(stop, Qt::LeftButton);
                QCOMPARE(clock.phase(), RunPhase::Stopped);
                QCOMPARE(view.phase(), RunPhase::Stopped);
                QCOMPARE(view.simulationFrame(), qint64(0));
                QCOMPARE(view.resolution(), exitResolution);
                QCOMPARE(view.av(), changedAv);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
                QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
                checkIndicator(*toggle, false);
                checkIndicator(*stop, true);
                QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
                QVERIFY(!view.previewCircles().isEmpty());
                QVERIFY(maxGreenNear(view.grab().toImage(), previewTopPoint(view, changedAv), dpr) >
                        background.green() + 10);
                QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                         referenceScene(view.size(), 0, changedAv, dpr, exitResolution, true,
                                        chosenIndex, false, RunPhase::Stopped));
                QVERIFY(!timer->isActive());
            } else {
                QTest::mouseClick(&view, Qt::LeftButton, {},
                                  projectLogical(view, view.frame()->pointPositionWorld).toPoint());
                QVERIFY(sourcePopup->isVisible());
                QTest::mouseClick(&view, Qt::RightButton, {}, {view.width() - 30, 60});
                QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
                auto *exitSegment = resolutionSegment(resolutionPopup, exitResolution);
                QVERIFY(exitSegment);
                const QPoint exitSourcePopupPos = sourcePopup->pos();
                const QPoint exitResolutionPopupPos = resolutionPopup->pos();
                QTest::mouseClick(exitSegment, Qt::LeftButton);
                QCOMPARE(view.resolution(), exitResolution);
                QCOMPARE(view.phase(), RunPhase::Held);
                QCOMPARE(view.simulationFrame(), qint64(finalFrame));
                checkHeldGeometry(changedAv, exitResolution);
                RenderedTotals exitTotals;
                checkRenderedImpulses(simulationGeometry(finalFrame, changedAv, exitResolution),
                                      true, chosenIndex, false, &exitTotals);
                QCOMPARE(exitTotals.rendered, 5 * (exitResolution + 1));
                QCOMPARE(exitTotals.chosen, exitTotals.rendered);
                QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
                QCOMPARE(sourcePopup->pos(), exitSourcePopupPos);
                QCOMPARE(resolutionPopup->pos(), exitResolutionPopupPos);
                const auto heldView = *view.frame();
                QTest::mouseClick(stop, Qt::LeftButton);
                QCOMPARE(clock.phase(), RunPhase::Stopped);
                QCOMPARE(view.phase(), RunPhase::Stopped);
                QCOMPARE(view.simulationFrame(), qint64(0));
                QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
                QCOMPARE(view.resolution(), exitResolution);
                QCOMPARE(view.av(), changedAv);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QCOMPARE(view.jelenpontColor(), chosen);
                QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
                checkGeometryAtFrame(0, changedAv, exitResolution);
                QVERIFY(simulationGeometry(0, changedAv, exitResolution).waves.empty());
                QCOMPARE(view.frame()->worldToView, heldView.worldToView);
                QCOMPARE(view.frame()->projection, heldView.projection);
                QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
                checkIndicator(*toggle, false);
                checkIndicator(*stop, true);
                QVERIFY(!view.previewCircles().isEmpty());
                QCOMPARE(view.previewCircles().size(), 4);
                const QImage stoppedPreviewImage = view.grab().toImage();
                const QColor previewPeak =
                    strongestPixelNear(stoppedPreviewImage, previewTopPoint(view, changedAv), dpr,
                                       background);
                QVERIFY(colorDistance(previewPeak, background) > 5);
                QVERIFY(shellColorMatches(previewPeak, background, chosen, 3.0, 0.7));
                QVERIFY(!shellColorMatches(previewPeak, background,
                                           Colors::complementaryColor(chosenIndex), 3.0, 0.7));
                QCOMPARE(sceneRegion(stoppedPreviewImage, dpr, 80),
                         referenceScene(view.size(), 0, changedAv, dpr, exitResolution, true,
                                        chosenIndex, false, RunPhase::Stopped));
                QVERIFY(!timer->isActive());

                const auto stoppedView = *view.frame();
                QTest::mouseClick(toggle, Qt::LeftButton);
                QCOMPARE(clock.phase(), RunPhase::Running);
                QCOMPARE(view.phase(), RunPhase::Running);
                QCOMPARE(view.simulationFrame(), qint64(0));
                QCOMPARE(view.resolution(), exitResolution);
                QCOMPARE(view.av(), changedAv);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QCOMPARE(view.frame()->worldToView, stoppedView.worldToView);
                QCOMPARE(view.frame()->projection, stoppedView.projection);
                QVERIFY(view.previewCircles().isEmpty());
                QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
                checkIndicator(*toggle, true);
                checkIndicator(*stop, false);
                QTRY_VERIFY(view.simulationFrame() >= 10);
                checkGeometryAtFrame(view.simulationFrame(), changedAv, exitResolution);
                RenderedTotals earlyTotals;
                checkRenderedImpulses(simulationGeometry(view.simulationFrame(), changedAv,
                                                         exitResolution),
                                      true, chosenIndex, false, &earlyTotals);
                QVERIFY(earlyTotals.rendered > 0);
                QTest::mouseClick(stop, Qt::LeftButton);
                QCOMPARE(clock.phase(), RunPhase::Stopped);
                QCOMPARE(view.phase(), RunPhase::Stopped);
                QCOMPARE(view.simulationFrame(), qint64(0));
                QVERIFY(!view.previewCircles().isEmpty());
                QCOMPARE(view.resolution(), exitResolution);
                QCOMPARE(view.av(), changedAv);
                QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                         referenceScene(view.size(), 0, changedAv, dpr, exitResolution, true,
                                        chosenIndex, false, RunPhase::Stopped));
            }
        }
    }
    void alternatingAvPauseHeldStopAndResolutionInteractions()
    {
        const int levels[]{1, 2, 5, 10};
        constexpr int chosenIndex = 2; // Azure chosen, Amber paired complementary
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        QVERIFY(chosen != complementary);
        struct ModeCase
        {
            bool alternating;
            bool complementaryDisplay;
        };
        const ModeCase modes[]{{false, false}, {false, true}, {true, true}, {true, false}};
        struct StateCase
        {
            RunPhase phase;
            qint64 frame;
        };
        const StateCase states[]{
            {RunPhase::Stopped, 0},
            {RunPhase::Running, 36},
            {RunPhase::Running, 90},
            {RunPhase::Paused, 45},
            {RunPhase::Paused, 105},
            {RunPhase::Held, finalFrame},
        };
        const double avStart = 0.5;
        const double avChanged = 2.5;

        FixtureView view;
        view.resize(400, 300);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        FixtureView reference;
        reference.resize(view.size());
        const auto referenceImage = [&](qint64 frame, double av, int resolution,
                                        bool alternating, bool complementaryDisplay,
                                        RunPhase phase) {
            reference.setSimulationFrame(0);
            reference.setPhase(RunPhase::Stopped);
            reference.setAv(av);
            reference.setResolution(resolution);
            reference.setAlternatingEnabled(alternating);
            reference.setComplementaryDisplayEnabled(complementaryDisplay);
            reference.setChosenColorIndex(chosenIndex);
            reference.setSimulationFrame(frame);
            reference.setPhase(phase);
            return sceneRegion(reference.grab().toImage(), dpr, 80);
        };

        const auto verifyRendered = [&](const SimulationGeometry &geometry, bool alternating,
                                        bool complementaryDisplay, int level, bool held) {
            RenderedTotals totals;
            checkRenderedImpulses(geometry, alternating, chosenIndex, complementaryDisplay, &totals);
            if (!alternating) {
                QCOMPARE(totals.rendered, int(geometry.waves.size()));
                QCOMPARE(totals.chosen, totals.rendered);
                QCOMPARE(totals.complementary, 0);
            } else if (complementaryDisplay) {
                QCOMPARE(totals.rendered, int(geometry.waves.size()));
                QCOMPARE(totals.chosen + totals.complementary, totals.rendered);
            } else {
                QCOMPARE(totals.chosen, totals.rendered);
                QCOMPARE(totals.complementary, 0);
            }
            if (held) {
                QCOMPARE(int(geometry.waves.size()), 10 * level);
                if (!alternating) {
                    QCOMPARE(totals.rendered, 10 * level);
                    QCOMPARE(totals.chosen, 10 * level);
                    QCOMPARE(totals.complementary, 0);
                } else if (complementaryDisplay) {
                    QCOMPARE(totals.rendered, 10 * level);
                    QCOMPARE(totals.chosen, 5 * level);
                    QCOMPARE(totals.complementary, 5 * level);
                } else {
                    QCOMPARE(totals.rendered, 5 * (level + 1));
                    QCOMPARE(totals.chosen, 5 * (level + 1));
                    QCOMPARE(totals.complementary, 0);
                }
            }
        };

        // Deterministic state matrix across levels, alternating/complementary modes,
        // stopped, running, paused and held states.
        for (int level : levels) {
            for (const ModeCase &mode : modes) {
                for (const StateCase &state : states) {
                    view.setSimulationFrame(0);
                    view.setPhase(RunPhase::Stopped);
                    view.setAv(avStart);
                    view.setResolution(level);
                    view.setAlternatingEnabled(mode.alternating);
                    view.setComplementaryDisplayEnabled(mode.complementaryDisplay);
                    view.setChosenColorIndex(chosenIndex);
                    view.setSimulationFrame(state.frame);
                    view.setPhase(state.phase);

                    const qint64 boundedFrame = std::clamp<qint64>(state.frame, 0, finalFrame);
                    const double time = boundedFrame / double(framesPerSecond);
                    const bool complementaryPhase =
                        ((boundedFrame / framesPerSecond) % 2) == 1;
                    const QColor phaseColor =
                        mode.alternating && complementaryPhase ? complementary : chosen;
                    QCOMPARE(view.simulationFrame(), state.frame);
                    QCOMPARE(view.phase(), state.phase);
                    QCOMPARE(view.resolution(), level);
                    QCOMPARE(view.av(), avStart);
                    QCOMPARE(view.chosenColorIndex(), chosenIndex);
                    QCOMPARE(view.chosenColor(), chosen);
                    QCOMPARE(view.complementaryColor(), complementary);
                    QCOMPARE(view.jelenpontColor(), phaseColor);
                    QVERIFY(near(view.frame()->pointPositionWorld.x(),
                                 float(avStart * time), 1e-3f));
                    checkGeometryAtFrame(state.frame, avStart, level);

                    const auto initialCircles = view.previewCircles();
                    if (state.phase == RunPhase::Stopped && state.frame == 0)
                        QCOMPARE(initialCircles.size(), 4);
                    else
                        QVERIFY(initialCircles.isEmpty());
                    const auto initialGeometry = simulationGeometry(state.frame, avStart, level);
                    verifyRendered(initialGeometry, mode.alternating,
                                   mode.complementaryDisplay, level,
                                   state.phase == RunPhase::Held);
                    if (state.phase == RunPhase::Held) {
                        // The full emitted set spans both impulse spaces, counting shared
                        // integer boundaries once, and retains complementary interiors.
                        QCOMPARE(initialGeometry.waves.front().emission, qint64(0));
                        QCOMPARE(initialGeometry.waves.back().emission, qint64(10 * level - 1));
                        QSet<qint64> emissions;
                        for (const auto &wave : initialGeometry.waves) {
                            QVERIFY(!emissions.contains(wave.emission));
                            emissions.insert(wave.emission);
                        }
                        for (int a = 1; a < 10; a += 2) {
                            for (int j = 1; j < level; ++j) {
                                const auto index = static_cast<std::size_t>(a * level + j);
                                const auto &wave = initialGeometry.waves[index];
                                QCOMPARE(wave.emission, qint64(a * level + j));
                                QVERIFY(!impulseRendering(wave, true, chosenIndex, false).rendered);
                            }
                        }
                    }
                    QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                             referenceImage(state.frame, avStart, level, mode.alternating,
                                            mode.complementaryDisplay, state.phase));

                    // AV recalculation from t = 0 at unchanged time, phase and resolution.
                    view.setAv(avChanged);
                    QCOMPARE(view.av(), avChanged);
                    QCOMPARE(view.simulationFrame(), state.frame);
                    QCOMPARE(view.phase(), state.phase);
                    QCOMPARE(view.resolution(), level);
                    QCOMPARE(view.jelenpontColor(), phaseColor);
                    QCOMPARE(view.chosenColorIndex(), chosenIndex);
                    QCOMPARE(view.chosenColor(), chosen);
                    QCOMPARE(view.complementaryColor(), complementary);
                    QVERIFY(near(view.frame()->pointPositionWorld.x(),
                                 float(avChanged * time), 1e-3f));
                    checkGeometryAtFrame(state.frame, avChanged, level);
                    const auto afterAvGeometry = simulationGeometry(state.frame, avChanged, level);
                    verifyRendered(afterAvGeometry, mode.alternating,
                                   mode.complementaryDisplay, level,
                                   state.phase == RunPhase::Held);
                    const auto afterAvCircles = view.previewCircles();
                    if (state.phase == RunPhase::Stopped && state.frame == 0) {
                        QCOMPARE(afterAvCircles.size(), initialCircles.size());
                        for (int i = 0; i < afterAvCircles.size(); ++i) {
                            QVERIFY(afterAvCircles[i].center != initialCircles[i].center);
                            QVERIFY(near(afterAvCircles[i].radius, initialCircles[i].radius));
                        }
                    } else {
                        QVERIFY(afterAvCircles.isEmpty());
                    }
                    const QImage afterAvScene = sceneRegion(view.grab().toImage(), dpr, 80);
                    QCOMPARE(afterAvScene,
                             referenceImage(state.frame, avChanged, level, mode.alternating,
                                            mode.complementaryDisplay, state.phase));

                    // Invalid AV values are ignored as before.
                    const auto preservedFrame = *view.frame();
                    view.setAv(-1.0);
                    view.setAv(std::numeric_limits<double>::quiet_NaN());
                    view.setAv(std::numeric_limits<double>::infinity());
                    QCOMPARE(view.av(), avChanged);
                    QCOMPARE(view.simulationFrame(), state.frame);
                    QCOMPARE(view.phase(), state.phase);
                    QCOMPARE(view.frame()->pointPositionWorld, preservedFrame.pointPositionWorld);

                    // Direct resolution change preserves state and recomputes the set.
                    const int nextLevel =
                        level == 1 ? 2 : level == 2 ? 5 : level == 5 ? 10 : 1;
                    view.setResolution(nextLevel);
                    QCOMPARE(view.resolution(), nextLevel);
                    QCOMPARE(view.av(), avChanged);
                    QCOMPARE(view.simulationFrame(), state.frame);
                    QCOMPARE(view.phase(), state.phase);
                    QCOMPARE(view.jelenpontColor(), phaseColor);
                    QCOMPARE(view.chosenColorIndex(), chosenIndex);
                    QCOMPARE(view.chosenColor(), chosen);
                    QCOMPARE(view.complementaryColor(), complementary);
                    QVERIFY(near(view.frame()->pointPositionWorld.x(),
                                 float(avChanged * time), 1e-3f));
                    checkGeometryAtFrame(state.frame, avChanged, nextLevel);
                    const auto afterResGeometry =
                        simulationGeometry(state.frame, avChanged, nextLevel);
                    verifyRendered(afterResGeometry, mode.alternating,
                                   mode.complementaryDisplay, nextLevel,
                                   state.phase == RunPhase::Held);
                    if (state.phase == RunPhase::Held) {
                        QCOMPARE(int(afterResGeometry.waves.size()), 10 * nextLevel);
                        QVERIFY(afterResGeometry.waves.back().emissionTime < 10.0);
                    }
                    const auto afterResCircles = view.previewCircles();
                    QCOMPARE(afterResCircles.size(), afterAvCircles.size());
                    for (int i = 0; i < afterResCircles.size(); ++i) {
                        QVERIFY(near(afterResCircles[i].center.x(),
                                     afterAvCircles[i].center.x()));
                        QVERIFY(near(afterResCircles[i].center.y(),
                                     afterAvCircles[i].center.y()));
                        QVERIFY(near(afterResCircles[i].radius, afterAvCircles[i].radius));
                    }
                    const QImage afterResScene = sceneRegion(view.grab().toImage(), dpr, 80);
                    QCOMPARE(afterResScene,
                             referenceImage(state.frame, avChanged, nextLevel,
                                            mode.alternating, mode.complementaryDisplay,
                                            state.phase));
                    if (state.phase == RunPhase::Stopped && state.frame == 0)
                        QCOMPARE(afterResScene, afterAvScene);
                }
            }
        }

        // Resolution selection through the actual CAP-9 popup segment preserves the
        // alternating state and recomputes the displayed subset in every state.
        FixtureView popupView;
        popupView.resize(500, 400);
        popupView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&popupView));
        const double popupDpr = popupView.devicePixelRatioF();
        FixtureView popupReference;
        popupReference.resize(popupView.size());
        const auto popupReferenceImage = [&](qint64 frame, double av, int resolution,
                                             bool complementaryDisplay, RunPhase phase) {
            popupReference.setSimulationFrame(0);
            popupReference.setPhase(RunPhase::Stopped);
            popupReference.setAv(av);
            popupReference.setResolution(resolution);
            popupReference.setAlternatingEnabled(true);
            popupReference.setComplementaryDisplayEnabled(complementaryDisplay);
            popupReference.setChosenColorIndex(chosenIndex);
            popupReference.setSimulationFrame(frame);
            popupReference.setPhase(phase);
            return sceneRegion(popupReference.grab().toImage(), popupDpr, 80);
        };
        popupView.setChosenColorIndex(chosenIndex);
        const double popupAv = 1.25;
        struct PopupState
        {
            RunPhase phase;
            qint64 frame;
        };
        const PopupState popupStates[]{
            {RunPhase::Stopped, 0},
            {RunPhase::Running, 30},
            {RunPhase::Paused, 90},
            {RunPhase::Held, finalFrame},
        };
        auto *resolutionPopup = popupView.findChild<QWidget *>("resolution-popup");
        QVERIFY(resolutionPopup);
        for (int level : levels) {
            for (const PopupState &state : popupStates) {
                for (bool complementaryDisplay : {false, true}) {
                    popupView.setSimulationFrame(0);
                    popupView.setPhase(RunPhase::Stopped);
                    popupView.setAv(popupAv);
                    popupView.setResolution(level);
                    popupView.setAlternatingEnabled(true);
                    popupView.setComplementaryDisplayEnabled(complementaryDisplay);
                    popupView.setChosenColorIndex(chosenIndex);
                    popupView.setSimulationFrame(state.frame);
                    popupView.setPhase(state.phase);

                    const qint64 boundedFrame = std::clamp<qint64>(state.frame, 0, finalFrame);
                    const bool complementaryPhase =
                        ((boundedFrame / framesPerSecond) % 2) == 1;
                    const QColor phaseColor = complementaryPhase ? complementary : chosen;
                    const auto beforeCircles = popupView.previewCircles();
                    const auto beforeFrame = *popupView.frame();

                    QTest::mouseClick(&popupView, Qt::RightButton, {}, {470, 100});
                    QVERIFY(resolutionPopup->isVisible());
                    const QPoint opened = resolutionPopup->pos();
                    const int nextLevel =
                        level == 1 ? 2 : level == 2 ? 5 : level == 5 ? 10 : 2;
                    auto *segment = resolutionSegment(resolutionPopup, nextLevel);
                    QVERIFY(segment);
                    QTest::mouseClick(segment, Qt::LeftButton);
                    QCOMPARE(popupView.resolution(), nextLevel);
                    QCOMPARE(popupView.simulationFrame(), state.frame);
                    QCOMPARE(popupView.phase(), state.phase);
                    QCOMPARE(popupView.av(), popupAv);
                    QCOMPARE(popupView.jelenpontColor(), phaseColor);
                    QCOMPARE(popupView.chosenColorIndex(), chosenIndex);
                    QCOMPARE(popupView.chosenColor(), chosen);
                    QCOMPARE(popupView.complementaryColor(), complementary);
                    QVERIFY(resolutionPopup->isVisible());
                    QCOMPARE(resolutionPopup->pos(), opened);
                    const auto afterFrame = *popupView.frame();
                    QCOMPARE(afterFrame.worldToView, beforeFrame.worldToView);
                    QCOMPARE(afterFrame.projection, beforeFrame.projection);
                    QCOMPARE(afterFrame.pointPositionWorld, beforeFrame.pointPositionWorld);
                    const auto afterCircles = popupView.previewCircles();
                    QCOMPARE(afterCircles.size(), beforeCircles.size());
                    for (int i = 0; i < afterCircles.size(); ++i) {
                        QVERIFY(near(afterCircles[i].center.x(), beforeCircles[i].center.x()));
                        QVERIFY(near(afterCircles[i].center.y(), beforeCircles[i].center.y()));
                        QVERIFY(near(afterCircles[i].radius, beforeCircles[i].radius));
                    }
                    checkGeometryAtFrame(state.frame, popupAv, nextLevel);
                    const auto geometry = simulationGeometry(state.frame, popupAv, nextLevel);
                    verifyRendered(geometry, true, complementaryDisplay, nextLevel,
                                   state.phase == RunPhase::Held);
                    if (state.phase == RunPhase::Held) {
                        QCOMPARE(int(geometry.waves.size()), 10 * nextLevel);
                        QVERIFY(geometry.waves.back().emissionTime < 10.0);
                        QVERIFY(afterCircles.isEmpty());
                    }
                    QTest::keyClick(resolutionPopup, Qt::Key_Escape);
                    QVERIFY(!resolutionPopup->isVisible());
                    QCOMPARE(sceneRegion(popupView.grab().toImage(), popupDpr, 80),
                             popupReferenceImage(state.frame, popupAv, nextLevel,
                                                 complementaryDisplay, state.phase));
                }
            }
        }
    }
    void alternatingHeldLifecycleAndPreview()
    {
        const int levels[]{1, 2, 5, 10};
        constexpr int chosenIndex = 1; // Sky blue chosen, Orange paired complementary
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        QVERIFY(chosen != complementary);
        const double previewAv = 0.5;
        const double changedPreviewAv = 1.25;

        // Source preview at stopped t = 0 stays the continuous chosen-color circle set,
        // independent of impulses, resolution and complementary display.
        FixtureView previewView;
        previewView.resize(500, 400);
        previewView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&previewView));
        const double previewDpr = previewView.devicePixelRatioF();
        const QColor previewBackground = previewView.frame()->background;
        previewView.setChosenColorIndex(chosenIndex);
        previewView.setAv(previewAv);
        previewView.setResolution(2);
        previewView.setAlternatingEnabled(true);
        previewView.setComplementaryDisplayEnabled(false);
        previewView.setSimulationFrame(0);
        previewView.setPhase(RunPhase::Stopped);

        const auto baselineCircles = previewView.previewCircles();
        QCOMPARE(baselineCircles.size(), 4);
        const QImage baselinePreview = previewView.grab().toImage();
        const auto checkPreviewPeak = [&](const QImage &image, double av) {
            const QPointF top = previewTopPoint(previewView, av);
            const QColor peak = strongestPixelNear(image, top, previewDpr, previewBackground);
            QVERIFY(colorDistance(peak, previewBackground) > 5);
            QVERIFY2(shellColorMatches(peak, previewBackground, chosen, 3.0, 0.7),
                     qPrintable(QStringLiteral("preview peak (%1,%2,%3)")
                                    .arg(peak.red())
                                    .arg(peak.green())
                                    .arg(peak.blue())));
            QVERIFY2(!shellColorMatches(peak, previewBackground, complementary, 3.0, 0.7),
                     qPrintable(QStringLiteral("preview peak showed complementary (%1,%2,%3)")
                                    .arg(peak.red())
                                    .arg(peak.green())
                                    .arg(peak.blue())));
        };
        checkPreviewPeak(baselinePreview, previewAv);
        const auto checkPreviewModes = [&](const QImage &expectedImage,
                                           const QList<PreviewCircle> &expectedCircles,
                                           double av) {
            for (int level : levels) {
                previewView.setResolution(level);
                for (bool alternating : {false, true}) {
                    previewView.setAlternatingEnabled(alternating);
                    for (bool complementaryDisplay : {false, true}) {
                        previewView.setComplementaryDisplayEnabled(complementaryDisplay);
                        QCOMPARE(previewView.phase(), RunPhase::Stopped);
                        QCOMPARE(previewView.simulationFrame(), qint64(0));
                        const auto circles = previewView.previewCircles();
                        QCOMPARE(circles.size(), expectedCircles.size());
                        for (int i = 0; i < circles.size(); ++i) {
                            QVERIFY(near(circles[i].center.x(),
                                         expectedCircles[i].center.x()));
                            QVERIFY(near(circles[i].center.y(),
                                         expectedCircles[i].center.y()));
                            QVERIFY(near(circles[i].radius, expectedCircles[i].radius));
                        }
                        const QImage image = previewView.grab().toImage();
                        QCOMPARE(image, expectedImage);
                        checkPreviewPeak(image, av);
                    }
                }
            }
        };
        checkPreviewModes(baselinePreview, baselineCircles, previewAv);

        // AV updates the stopped preview immediately, keeping its continuous form.
        previewView.setResolution(2);
        previewView.setAlternatingEnabled(true);
        previewView.setComplementaryDisplayEnabled(false);
        previewView.setAv(changedPreviewAv);
        QCOMPARE(previewView.av(), changedPreviewAv);
        QCOMPARE(previewView.simulationFrame(), qint64(0));
        QCOMPARE(previewView.phase(), RunPhase::Stopped);
        QCOMPARE(previewView.jelenpontColor(), chosen);
        const auto changedCircles = previewView.previewCircles();
        QCOMPARE(changedCircles.size(), baselineCircles.size());
        for (int i = 0; i < changedCircles.size(); ++i) {
            QVERIFY(changedCircles[i].center != baselineCircles[i].center);
            QVERIFY(near(changedCircles[i].radius, baselineCircles[i].radius));
        }
        const QImage changedPreview = previewView.grab().toImage();
        QVERIFY(changedPreview != baselinePreview);
        checkPreviewPeak(changedPreview, changedPreviewAv);
        QCOMPARE(sceneRegion(changedPreview, previewDpr, 80),
                 referenceScene(previewView.size(), 0, changedPreviewAv, previewDpr, 2, true,
                                chosenIndex, false, RunPhase::Stopped));
        checkPreviewModes(changedPreview, changedCircles, changedPreviewAv);
        const QImage beforeInvalidPreview = previewView.grab().toImage();
        previewView.setAv(-1.0);
        previewView.setAv(std::numeric_limits<double>::quiet_NaN());
        previewView.setAv(std::numeric_limits<double>::infinity());
        QCOMPARE(previewView.av(), changedPreviewAv);
        QCOMPARE(previewView.simulationFrame(), qint64(0));
        QCOMPARE(previewView.phase(), RunPhase::Stopped);
        const auto afterInvalidCircles = previewView.previewCircles();
        QCOMPARE(afterInvalidCircles.size(), changedCircles.size());
        for (int i = 0; i < afterInvalidCircles.size(); ++i) {
            QVERIFY(near(afterInvalidCircles[i].center.x(), changedCircles[i].center.x()));
            QVERIFY(near(afterInvalidCircles[i].center.y(), changedCircles[i].center.y()));
            QVERIFY(near(afterInvalidCircles[i].radius, changedCircles[i].radius));
        }
        QCOMPARE(previewView.grab().toImage(), beforeInvalidPreview);
        previewView.hide();

        // One bounded real-clock lifecycle through the public controls/clock seams.
        FixtureView view;
        view.resize(700, 480);
        constexpr int initialResolution = 2;
        auto clockOwner = openClock(view, FrameHandling::Drop, initialResolution, true, false);
        QVERIFY(clockOwner);
        EmissionClock &clock = *clockOwner;
        RunControls controls(view, clock);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto *toggle = controls.findChild<QToolButton *>("play");
        auto *stop = controls.findChild<QToolButton *>("stop");
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        auto *field = view.findChild<QLineEdit *>("av-field");
        auto *timer = clock.findChild<QChronoTimer *>();
        QVERIFY(toggle && stop && sourcePopup && resolutionPopup && field && timer);
        const double dpr = view.devicePixelRatioF();
        const QColor background = view.frame()->background;
        const double startAv = 0.25;
        const double pausedAv = 0.4;
        const double heldAv = 0.3;
        view.setChosenColorIndex(chosenIndex);
        view.setAv(startAv);
        const auto checkPreviewColorAt = [&](double av) {
            const QImage image = view.grab().toImage();
            const QPointF top = previewTopPoint(view, av);
            const QColor peak = strongestPixelNear(image, top, dpr, background);
            QVERIFY(colorDistance(peak, background) > 5);
            QVERIFY(shellColorMatches(peak, background, chosen, 3.0, 0.7));
            QVERIFY(!shellColorMatches(peak, background, complementary, 3.0, 0.7));
        };

        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QCOMPARE(view.phase(), RunPhase::Stopped);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
        QCOMPARE(stop->accessibleName(), QStringLiteral("Stop"));
        checkIndicator(*toggle, false);
        checkIndicator(*stop, true);
        QVERIFY(!timer->isActive());
        QCOMPARE(view.previewCircles().size(), 4);
        checkPreviewColorAt(startAv);
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 referenceScene(view.size(), 0, startAv, dpr, initialResolution, true,
                                chosenIndex, false, RunPhase::Stopped));

        // Stop while stopped is a reset no-op retaining AV/resolution/preview.
        QTest::mouseClick(stop, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QCOMPARE(view.phase(), RunPhase::Stopped);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
        checkIndicator(*toggle, false);
        checkIndicator(*stop, true);
        QVERIFY(!timer->isActive());
        QCOMPARE(view.av(), startAv);
        QCOMPARE(view.resolution(), initialResolution);
        QCOMPARE(view.previewCircles().size(), 4);

        // Run, then pause in the visible phase.
        QTest::mouseClick(toggle, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
        checkIndicator(*toggle, true);
        checkIndicator(*stop, false);
        QVERIFY(view.previewCircles().isEmpty());
        // Pause inside the visible phase on a painted visible frame, driven by the
        // view's paint signal instead of scheduler timing windows.
        qint64 pausedFrame = -1;
        const auto pauseVisibleConnection =
            connect(&view, &SpaceView::framePainted, &view, [&] {
                if (clock.phase() != RunPhase::Running)
                    return;
                const qint64 frame = view.simulationFrame();
                if (frame <= 0 || frame >= finalFrame ||
                    ((frame / framesPerSecond) % 2) != 0)
                    return;
                toggle->click();
                if (clock.phase() == RunPhase::Paused)
                    pausedFrame = frame;
            });
        QTRY_VERIFY_WITH_TIMEOUT(pausedFrame >= 0, 5000);
        disconnect(pauseVisibleConnection);
        QVERIFY(pausedFrame >= 0);
        QCOMPARE(clock.phase(), RunPhase::Paused);
        QCOMPARE(view.phase(), RunPhase::Paused);
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Resume"));
        checkIndicator(*toggle, true);
        checkIndicator(*stop, false);
        QVERIFY(!timer->isActive());
        const bool pausedComplementary =
            ((std::clamp<qint64>(pausedFrame, 0, finalFrame) / framesPerSecond) % 2) == 1;
        QVERIFY(!pausedComplementary);
        QCOMPARE(view.jelenpontColor(), pausedComplementary ? complementary : chosen);
        QVERIFY(view.previewCircles().isEmpty());
        const QImage pausedImage = sceneRegion(view.grab().toImage(), dpr, 80);
        QCOMPARE(pausedImage,
                 referenceScene(view.size(), pausedFrame, startAv, dpr, initialResolution,
                                true, chosenIndex, false, RunPhase::Paused));
        QTest::qWait(80);
        view.repaint();
        QCOMPARE(clock.phase(), RunPhase::Paused);
        QCOMPARE(view.phase(), RunPhase::Paused);
        QCOMPARE(view.simulationFrame(), pausedFrame);
        QCOMPARE(view.jelenpontColor(), pausedComplementary ? complementary : chosen);
        QVERIFY(!timer->isActive());
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80), pausedImage);

        // AV recalculation while paused through the source popup field.
        const QPointF pausedSource = projectLogical(view, view.frame()->pointPositionWorld);
        QTest::mouseClick(&view, Qt::LeftButton, {}, pausedSource.toPoint());
        QVERIFY(sourcePopup->isVisible());
        const QPoint pausedPopupPos = sourcePopup->pos();
        field->setText("0.4");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), pausedAv);
        QCOMPARE(field->text(), QStringLiteral("0.4"));
        QCOMPARE(clock.phase(), RunPhase::Paused);
        QCOMPARE(view.phase(), RunPhase::Paused);
        QCOMPARE(view.simulationFrame(), pausedFrame);
        QCOMPARE(view.resolution(), initialResolution);
        QCOMPARE(view.jelenpontColor(), pausedComplementary ? complementary : chosen);
        QCOMPARE(view.chosenColorIndex(), chosenIndex);
        QCOMPARE(view.chosenColor(), chosen);
        QCOMPARE(view.complementaryColor(), complementary);
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), pausedPopupPos);
        QVERIFY(view.previewCircles().isEmpty());
        QVERIFY(near(view.frame()->pointPositionWorld.x(),
                     float(pausedAv * pausedFrame / double(framesPerSecond)), 1e-4f));
        checkGeometryAtFrame(pausedFrame, pausedAv, initialResolution);
        RenderedTotals pausedTotals;
        checkRenderedImpulses(simulationGeometry(pausedFrame, pausedAv, initialResolution), true,
                              chosenIndex, false, &pausedTotals);
        QCOMPARE(pausedTotals.chosen, pausedTotals.rendered);
        QCOMPARE(pausedTotals.complementary, 0);
        QVERIFY(pausedTotals.rendered > 0);
        QTest::keyClick(sourcePopup, Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 referenceScene(view.size(), pausedFrame, pausedAv, dpr, initialResolution,
                                true, chosenIndex, false, RunPhase::Paused));

        // Resume continues from the frozen time, then pause in the complementary phase.
        QTest::mouseClick(toggle, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
        checkIndicator(*toggle, true);
        checkIndicator(*stop, false);
        QVERIFY(view.simulationFrame() >= pausedFrame);
        QVERIFY(view.previewCircles().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() > pausedFrame, 3000);
        // Pause inside the complementary phase on a painted complementary frame.
        qint64 pausedCompFrame = -1;
        const auto pauseCompConnection =
            connect(&view, &SpaceView::framePainted, &view, [&] {
                if (clock.phase() != RunPhase::Running)
                    return;
                const qint64 frame = view.simulationFrame();
                if (frame <= pausedFrame || frame >= finalFrame ||
                    ((frame / framesPerSecond) % 2) != 1)
                    return;
                toggle->click();
                if (clock.phase() == RunPhase::Paused)
                    pausedCompFrame = frame;
            });
        QTRY_VERIFY_WITH_TIMEOUT(pausedCompFrame >= 0, 5000);
        disconnect(pauseCompConnection);
        QVERIFY(pausedCompFrame >= 0);
        QCOMPARE(clock.phase(), RunPhase::Paused);
        QCOMPARE(view.phase(), RunPhase::Paused);
        QVERIFY(pausedCompFrame > pausedFrame);
        QVERIFY(!timer->isActive());
        const bool pausedCompComplementary =
            ((std::clamp<qint64>(pausedCompFrame, 0, finalFrame) / framesPerSecond) % 2) == 1;
        QVERIFY(pausedCompComplementary);
        QCOMPARE(view.jelenpontColor(), pausedCompComplementary ? complementary : chosen);
        QCOMPARE(view.av(), pausedAv);
        QCOMPARE(view.resolution(), initialResolution);
        QCOMPARE(view.chosenColor(), chosen);
        QCOMPARE(view.complementaryColor(), complementary);
        QVERIFY(view.previewCircles().isEmpty());
        const QImage pausedCompImage = sceneRegion(view.grab().toImage(), dpr, 80);
        QCOMPARE(pausedCompImage,
                 referenceScene(view.size(), pausedCompFrame, pausedAv, dpr, initialResolution,
                                true, chosenIndex, false, RunPhase::Paused));
        checkGeometryAtFrame(pausedCompFrame, pausedAv, initialResolution);
        RenderedTotals compTotals;
        checkRenderedImpulses(simulationGeometry(pausedCompFrame, pausedAv, initialResolution),
                              true, chosenIndex, false, &compTotals);
        QCOMPARE(compTotals.chosen, compTotals.rendered);
        QCOMPARE(compTotals.complementary, 0);
        QVERIFY(compTotals.rendered > 0);
        QTest::qWait(80);
        view.repaint();
        QCOMPARE(clock.phase(), RunPhase::Paused);
        QCOMPARE(view.simulationFrame(), pausedCompFrame);
        QCOMPARE(view.jelenpontColor(), pausedCompComplementary ? complementary : chosen);
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80), pausedCompImage);

        // Resume from the frozen complementary phase, then pause again for Stop.
        QTest::mouseClick(toggle, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.simulationFrame(), pausedCompFrame);
        QCOMPARE(view.jelenpontColor(), complementary);
        QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() > pausedCompFrame, 3000);
        const qint64 resumedCompFrame = view.simulationFrame();
        const bool resumedCompComplementary =
            ((std::clamp<qint64>(resumedCompFrame, 0, finalFrame) / framesPerSecond) % 2) == 1;
        QCOMPARE(view.jelenpontColor(),
                 resumedCompComplementary ? complementary : chosen);
        QTest::mouseClick(toggle, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Paused);
        QCOMPARE(view.phase(), RunPhase::Paused);
        const qint64 stoppedPausedFrame = view.simulationFrame();
        QVERIFY(stoppedPausedFrame >= pausedCompFrame);
        QVERIFY(!timer->isActive());

        // Stop from paused clears the emitted set and restores the t = 0 preview.
        QTest::mouseClick(stop, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QCOMPARE(view.phase(), RunPhase::Stopped);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
        checkIndicator(*toggle, false);
        checkIndicator(*stop, true);
        QVERIFY(!timer->isActive());
        QCOMPARE(view.av(), pausedAv);
        QCOMPARE(view.resolution(), initialResolution);
        QCOMPARE(view.chosenColorIndex(), chosenIndex);
        QCOMPARE(view.chosenColor(), chosen);
        QCOMPARE(view.complementaryColor(), complementary);
        QCOMPARE(view.jelenpontColor(), chosen);
        QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
        checkGeometryAtFrame(0, pausedAv, initialResolution);
        QVERIFY(simulationGeometry(0, pausedAv, initialResolution).waves.empty());
        QCOMPARE(view.previewCircles().size(), 4);
        checkPreviewColorAt(pausedAv);
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 referenceScene(view.size(), 0, pausedAv, dpr, initialResolution, true,
                                chosenIndex, false, RunPhase::Stopped));

        // New run starts visible-first, then Stop during the running phase clears it.
        QTest::mouseClick(toggle, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.jelenpontColor(), chosen);
        QVERIFY(view.previewCircles().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 2, 3000);
        const qint64 earlyVisibleFrame = view.simulationFrame();
        const bool earlyComplementary =
            ((std::clamp<qint64>(earlyVisibleFrame, 0, finalFrame) / framesPerSecond) % 2) == 1;
        QCOMPARE(view.jelenpontColor(), earlyComplementary ? complementary : chosen);
        checkGeometryAtFrame(earlyVisibleFrame, pausedAv, initialResolution);
        const auto earlyGeometry =
            simulationGeometry(earlyVisibleFrame, pausedAv, initialResolution);
        QVERIFY(!earlyGeometry.waves.empty());
        QCOMPARE(earlyGeometry.waves.front().emission, qint64(0));
        QVERIFY(impulseRendering(earlyGeometry.waves.front(), true, chosenIndex, false).rendered);
        RenderedTotals earlyTotals;
        checkRenderedImpulses(earlyGeometry, true, chosenIndex, false, &earlyTotals);
        QCOMPARE(earlyTotals.chosen, earlyTotals.rendered);
        QCOMPARE(earlyTotals.complementary, 0);
        QVERIFY(earlyTotals.rendered > 0);
        const auto runningTransform = *view.frame();
        QTest::mouseClick(stop, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QCOMPARE(view.phase(), RunPhase::Stopped);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.av(), pausedAv);
        QCOMPARE(view.resolution(), initialResolution);
        QCOMPARE(view.frame()->worldToView, runningTransform.worldToView);
        QCOMPARE(view.frame()->projection, runningTransform.projection);
        QCOMPARE(view.jelenpontColor(), chosen);
        QVERIFY(!timer->isActive());
        QCOMPARE(view.previewCircles().size(), 4);
        QVERIFY(simulationGeometry(0, pausedAv, initialResolution).waves.empty());

        // Full run reaches the held t = 10 endpoint with alternating impulses active.
        QTest::mouseClick(toggle, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
        checkIndicator(*toggle, true);
        checkIndicator(*stop, false);
        QVERIFY(view.previewCircles().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(clock.phase() == RunPhase::Held, 25000);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(finalFrame));
        QVERIFY(!clock.isRunning());
        QVERIFY(!timer->isActive());
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
        checkIndicator(*toggle, false);
        checkIndicator(*stop, true);
        QCOMPARE(view.av(), pausedAv);
        QCOMPARE(view.resolution(), initialResolution);
        QCOMPARE(view.chosenColorIndex(), chosenIndex);
        QCOMPARE(view.chosenColor(), chosen);
        QCOMPARE(view.complementaryColor(), complementary);
        QCOMPARE(view.jelenpontColor(), chosen);
        QVERIFY(view.previewCircles().isEmpty());
        QVERIFY(near(view.frame()->pointPositionWorld.x(), float(pausedAv * 10.0), 1e-4f));
        checkHeldGeometry(pausedAv, initialResolution);
        const auto heldGeometry = simulationGeometry(finalFrame, pausedAv, initialResolution);
        QCOMPARE(int(heldGeometry.waves.size()), 10 * initialResolution);
        RenderedTotals heldTotals;
        checkRenderedImpulses(heldGeometry, true, chosenIndex, false, &heldTotals);
        QCOMPARE(heldTotals.rendered, 5 * (initialResolution + 1));
        QCOMPARE(heldTotals.rendered, 15);
        QCOMPARE(heldTotals.chosen, heldTotals.rendered);
        QCOMPARE(heldTotals.complementary, 0);
        const QImage heldImage = sceneRegion(view.grab().toImage(), dpr, 80);
        QCOMPARE(heldImage,
                 referenceScene(view.size(), finalFrame, pausedAv, dpr, initialResolution,
                                true, chosenIndex, false, RunPhase::Held));
        QTest::qWait(110);
        view.repaint();
        QCOMPARE(clock.phase(), RunPhase::Held);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(finalFrame));
        QVERIFY(!timer->isActive());
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80), heldImage);

        // Held AV recalculation through the open source popup keeps t = 10 held.
        const QPointF heldSource = projectLogical(view, view.frame()->pointPositionWorld);
        QTest::mouseClick(&view, Qt::LeftButton, {}, heldSource.toPoint());
        QVERIFY(sourcePopup->isVisible());
        const QPoint heldSourcePopupPos = sourcePopup->pos();
        field->setText("0.3");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), heldAv);
        QCOMPARE(field->text(), QStringLiteral("0.3"));
        QCOMPARE(clock.phase(), RunPhase::Held);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(finalFrame));
        QCOMPARE(view.resolution(), initialResolution);
        QCOMPARE(view.chosenColorIndex(), chosenIndex);
        QCOMPARE(view.jelenpontColor(), chosen);
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), heldSourcePopupPos);
        QVERIFY(view.previewCircles().isEmpty());
        QVERIFY(near(view.frame()->pointPositionWorld.x(), float(heldAv * 10.0), 1e-4f));
        checkHeldGeometry(heldAv, initialResolution);
        const auto heldAvGeometry = simulationGeometry(finalFrame, heldAv, initialResolution);
        QCOMPARE(int(heldAvGeometry.waves.size()), 10 * initialResolution);
        QVERIFY(heldAvGeometry.waves.back().emissionTime < 10.0);
        RenderedTotals heldAvTotals;
        checkRenderedImpulses(heldAvGeometry, true, chosenIndex, false, &heldAvTotals);
        QCOMPARE(heldAvTotals.rendered, 15);
        QCOMPARE(heldAvTotals.chosen, 15);
        QCOMPARE(heldAvTotals.complementary, 0);
        QTest::keyClick(sourcePopup, Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 referenceScene(view.size(), finalFrame, heldAv, dpr, initialResolution,
                                true, chosenIndex, false, RunPhase::Held));

        // Held resolution change through the popup recomputes the set without emission.
        QTest::mouseClick(&view, Qt::RightButton, {}, {120, 100});
        QVERIFY(resolutionPopup->isVisible());
        const QPoint heldResolutionPopupPos = resolutionPopup->pos();
        constexpr int heldResolution = 5;
        auto *resolutionFive = resolutionSegment(resolutionPopup, heldResolution);
        QVERIFY(resolutionFive);
        QTest::mouseClick(resolutionFive, Qt::LeftButton);
        QCOMPARE(view.resolution(), heldResolution);
        QCOMPARE(clock.phase(), RunPhase::Held);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(finalFrame));
        QCOMPARE(view.av(), heldAv);
        QCOMPARE(view.chosenColorIndex(), chosenIndex);
        QCOMPARE(view.chosenColor(), chosen);
        QCOMPARE(view.complementaryColor(), complementary);
        QCOMPARE(view.jelenpontColor(), chosen);
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), heldResolutionPopupPos);
        QVERIFY(view.previewCircles().isEmpty());
        QVERIFY(near(view.frame()->pointPositionWorld.x(), float(heldAv * 10.0), 1e-4f));
        checkHeldGeometry(heldAv, heldResolution);
        const auto heldResolutionGeometry =
            simulationGeometry(finalFrame, heldAv, heldResolution);
        QCOMPARE(int(heldResolutionGeometry.waves.size()), 10 * heldResolution);
        QCOMPARE(int(heldResolutionGeometry.waves.size()), 50);
        QVERIFY(heldResolutionGeometry.waves.back().emissionTime < 10.0);
        RenderedTotals heldResolutionTotals;
        checkRenderedImpulses(heldResolutionGeometry, true, chosenIndex, false,
                              &heldResolutionTotals);
        QCOMPARE(heldResolutionTotals.rendered, 5 * (heldResolution + 1));
        QCOMPARE(heldResolutionTotals.rendered, 30);
        QCOMPARE(heldResolutionTotals.chosen, 30);
        QCOMPARE(heldResolutionTotals.complementary, 0);
        QTest::keyClick(resolutionPopup, Qt::Key_Escape);
        QVERIFY(!resolutionPopup->isVisible());
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 referenceScene(view.size(), finalFrame, heldAv, dpr, heldResolution,
                                true, chosenIndex, false, RunPhase::Held));

        // Camera and zoom remain usable while held and are retained by the new run.
        const auto heldTransform = *view.frame();
        QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
        QTest::mouseMove(&view, {100, 70});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {100, 70});
        QVERIFY(view.frame()->worldToView != heldTransform.worldToView);
        QCOMPARE(clock.phase(), RunPhase::Held);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(finalFrame));
        QCOMPARE(view.av(), heldAv);
        QCOMPARE(view.resolution(), heldResolution);
        QCOMPARE(view.jelenpontColor(), chosen);
        QVERIFY(view.previewCircles().isEmpty());
        scroll(view, {0, 120});
        QVERIFY(view.frame()->projection != heldTransform.projection);
        QCOMPARE(clock.phase(), RunPhase::Held);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(finalFrame));
        QVERIFY(!timer->isActive());
        const auto heldMovedView = *view.frame();

        // Toggle at held starts a new visible-first run at t = 0 with retained state.
        QTest::mouseClick(toggle, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Pause"));
        checkIndicator(*toggle, true);
        checkIndicator(*stop, false);
        QCOMPARE(view.av(), heldAv);
        QCOMPARE(view.resolution(), heldResolution);
        QCOMPARE(view.chosenColorIndex(), chosenIndex);
        QCOMPARE(view.chosenColor(), chosen);
        QCOMPARE(view.complementaryColor(), complementary);
        QCOMPARE(view.jelenpontColor(), chosen);
        QCOMPARE(view.frame()->worldToView, heldMovedView.worldToView);
        QCOMPARE(view.frame()->projection, heldMovedView.projection);
        QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
        QVERIFY(view.previewCircles().isEmpty());
        QVERIFY(!sourcePopup->isVisible());
        QVERIFY(!resolutionPopup->isVisible());
        QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 2, 3000);
        const qint64 restartedFrame = view.simulationFrame();
        const bool restartedComplementary =
            ((std::clamp<qint64>(restartedFrame, 0, finalFrame) / framesPerSecond) % 2) == 1;
        QCOMPARE(view.jelenpontColor(), restartedComplementary ? complementary : chosen);
        checkGeometryAtFrame(restartedFrame, heldAv, heldResolution);
        const auto restartedGeometry =
            simulationGeometry(restartedFrame, heldAv, heldResolution);
        QVERIFY(!restartedGeometry.waves.empty());
        QCOMPARE(restartedGeometry.waves.front().emission, qint64(0));
        QVERIFY(impulseRendering(restartedGeometry.waves.front(), true, chosenIndex, false).rendered);
        RenderedTotals restartedTotals;
        checkRenderedImpulses(restartedGeometry, true, chosenIndex, false, &restartedTotals);
        QCOMPARE(restartedTotals.chosen, restartedTotals.rendered);
        QCOMPARE(restartedTotals.complementary, 0);
        QVERIFY(restartedTotals.rendered > 0);

        // Final Stop clears the restarted run and restores the t = 0 preview.
        QTest::mouseClick(stop, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QCOMPARE(view.phase(), RunPhase::Stopped);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(toggle->accessibleName(), QStringLiteral("Play"));
        checkIndicator(*toggle, false);
        checkIndicator(*stop, true);
        QVERIFY(!timer->isActive());
        QCOMPARE(view.av(), heldAv);
        QCOMPARE(view.resolution(), heldResolution);
        QCOMPARE(view.chosenColorIndex(), chosenIndex);
        QCOMPARE(view.jelenpontColor(), chosen);
        QCOMPARE(view.frame()->worldToView, heldMovedView.worldToView);
        QCOMPARE(view.frame()->projection, heldMovedView.projection);
        QCOMPARE(view.frame()->pointPositionWorld, QVector3D(0, 0, 0));
        QVERIFY(!sourcePopup->isVisible());
        QVERIFY(!resolutionPopup->isVisible());
        QCOMPARE(view.previewCircles().size(), 4);
        checkGeometryAtFrame(0, heldAv, heldResolution);
        QVERIFY(simulationGeometry(0, heldAv, heldResolution).waves.empty());
        checkPreviewColorAt(heldAv);

        FixtureView stoppedReference;
        stoppedReference.resize(view.size());
        stoppedReference.show();
        QVERIFY(QTest::qWaitForWindowExposed(&stoppedReference));
        stoppedReference.setChosenColorIndex(chosenIndex);
        stoppedReference.setAlternatingEnabled(true);
        stoppedReference.setComplementaryDisplayEnabled(false);
        stoppedReference.setResolution(heldResolution);
        stoppedReference.setAv(heldAv);
        stoppedReference.setSimulationFrame(0);
        stoppedReference.setPhase(RunPhase::Stopped);
        QTest::mousePress(&stoppedReference, Qt::LeftButton, {}, {20, 20});
        QTest::mouseMove(&stoppedReference, {100, 70});
        QTest::mouseRelease(&stoppedReference, Qt::LeftButton, {}, {100, 70});
        scroll(stoppedReference, {0, 120});
        QCOMPARE(stoppedReference.frame()->worldToView, view.frame()->worldToView);
        QCOMPARE(stoppedReference.frame()->projection, view.frame()->projection);
        QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                 sceneRegion(stoppedReference.grab().toImage(), dpr, 80));
        stoppedReference.hide();
    }
};

QTEST_MAIN(GuiRunLifecycleTest)
#include "gui-run-lifecycle-test.moc"
