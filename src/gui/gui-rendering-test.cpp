// Created by GPT-6.3 Astra; split by topic for story 4.1 by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "gui-test-support.h"

class GuiRenderingTest : public QObject
{
    Q_OBJECT

private slots:
    void geometryDesktopHelperForwardsCore()
    {
        const auto verifyParity = [](const SimulationGeometry &oracle,
                                     const chaos::interaction::Snapshot &snapshot) {
            QVERIFY(near(oracle.sourceX, snapshot.sourceX));
            QCOMPARE(oracle.waves.size(), snapshot.waves.size());
            for (std::size_t i = 0; i < oracle.waves.size(); ++i) {
                QCOMPARE(oracle.waves[i].emission, snapshot.waves[i].emission);
                QCOMPARE(oracle.waves[i].resolution, snapshot.waves[i].resolution);
                QVERIFY(near(oracle.waves[i].emissionTime, snapshot.waves[i].emissionTime));
                QVERIFY(near(oracle.waves[i].centerX, snapshot.waves[i].centerX));
                QVERIFY(near(oracle.waves[i].radius, snapshot.waves[i].radius));
            }
        };

        for (int resolution : {1, 2, 5, 10}) {
            const std::string config =
                resolution == 1 ? std::string{} : "resolution = " + std::to_string(resolution) + "\n";
            auto opened = Session::open(config, false);
            QVERIFY(opened.session);
            Session session = std::move(*opened.session);
            const auto started = session.dispatch(SessionInput::toggle(), 0ns);
            QVERIFY(started.outcome == SessionOutcome::Applied && started.effects.wakeToken);
            chaos::interaction::SessionEffects effects = started.effects;
            for (qint64 frame = 0; frame <= finalFrame; ++frame) {
                if (frame > 0) {
                    QVERIFY(effects.wakeToken.has_value());
                    const std::chrono::nanoseconds deadline((frame * 1'000'000'000 + 59) / 60);
                    effects = session.wake(*effects.wakeToken, deadline);
                    QCOMPARE(session.view().snapshot.frame, frame);
                }
                for (double av : {0.0, 0.5, 1.0, 2.0, 7.25}) {
                    session.dispatch(SessionInput::setAv(av), 0ns);
                    verifyParity(simulationGeometry(frame, av, resolution), session.view().snapshot);
                }
            }
        }
        for (int resolution : {0, -1}) {
            const std::string config = "resolution = " + std::to_string(resolution) + "\n";
            auto opened = Session::open(config, false);
            QVERIFY(opened.session);
            QCOMPARE(opened.settings.simulation.resolution, 1);
            const auto atSixty =
                sessionViewAt(config + "frame_handling = \"drop\"\n", 60, 0.5);
            QCOMPARE(atSixty.snapshot.frame, qint64(60));
            verifyParity(simulationGeometry(60, 0.5, resolution), atSixty.snapshot);
            const auto atHeld =
                sessionViewAt(config + "frame_handling = \"drop\"\n", finalFrame, 0.5);
            QCOMPARE(atHeld.snapshot.frame, finalFrame);
            QCOMPARE(atHeld.snapshot.phase, RunPhase::Held);
            verifyParity(simulationGeometry(finalFrame, 0.5, resolution), atHeld.snapshot);
        }

        // Wake before the first deadline keeps the running session at frame 0;
        // a late wake clamps at the held frame 600 endpoint.
        {
            auto opened = Session::open(clockConfig(FrameHandling::Drop), false);
            QVERIFY(opened.session);
            Session early = std::move(*opened.session);
            early.dispatch(SessionInput::setAv(0.5), 0ns);
            const auto started = early.dispatch(SessionInput::toggle(), 0ns);
            QVERIFY(started.effects.wakeToken.has_value());
            const auto earlyDeadline = (1'000'000'000LL + 59) / 60;
            early.wake(*started.effects.wakeToken, std::chrono::nanoseconds{earlyDeadline - 1});
            QCOMPARE(early.view().snapshot.frame, qint64(0));
            verifyParity(simulationGeometry(0, 0.5), early.view().snapshot);

            auto heldOpened = Session::open(clockConfig(FrameHandling::Drop), false);
            QVERIFY(heldOpened.session);
            Session held = std::move(*heldOpened.session);
            held.dispatch(SessionInput::setAv(0.5), 0ns);
            const auto heldStarted = held.dispatch(SessionInput::toggle(), 0ns);
            QVERIFY(heldStarted.effects.wakeToken.has_value());
            held.wake(*heldStarted.effects.wakeToken, std::chrono::seconds(20));
            QCOMPARE(held.view().snapshot.frame, finalFrame);
            QCOMPARE(held.view().snapshot.phase, RunPhase::Held);
            verifyParity(simulationGeometry(finalFrame + 1, 0.5), held.view().snapshot);
        }
        QCOMPARE(simulationGeometry(60, 0.5).waves.size(), simulationGeometry(60, 0.5, 1).waves.size());
    }
    void roleAdapterColorMapping()
    {
        static_assert(Colors::paletteSize == 10, "role mapping test expects all ten palette pairs");
        const auto verifyRoles = [](const FrameView &view, SourceRole expectedSource,
                                    std::initializer_list<ShellRole> expectedShells) {
            QVERIFY(view.roles.source == expectedSource);
            QCOMPARE(view.roles.shells.size(), expectedShells.size());
            std::size_t index = 0;
            for (ShellRole expected : expectedShells) {
                QVERIFY(view.roles.shells[index] == expected);
                ++index;
            }
        };

        // Production Session classification at frame 96 with N = 2 covers the
        // four emitted shells and the source in each configuration.
        const char *baseConfig = "resolution = 2\n";
        const char *alternatingConfig =
            "resolution = 2\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n";
        const auto continuous =
            sessionViewAt(baseConfig, 96);
        verifyRoles(continuous, SourceRole::Chosen,
                    {ShellRole::Chosen, ShellRole::Chosen, ShellRole::Chosen,
                     ShellRole::Chosen});
        const auto continuousComplement =
            sessionViewAt("resolution = 2\ncomplementary_display = true\n", 96);
        verifyRoles(continuousComplement, SourceRole::Chosen,
                    {ShellRole::Chosen, ShellRole::Chosen, ShellRole::Chosen,
                     ShellRole::Chosen});
        const auto alternating = sessionViewAt(alternatingConfig, 96);
        verifyRoles(alternating, SourceRole::Paired,
                    {ShellRole::Chosen, ShellRole::Chosen, ShellRole::Chosen,
                     ShellRole::Hidden});
        const auto alternatingComplement =
            sessionViewAt(std::string(alternatingConfig) + "complementary_display = true\n", 96);
        verifyRoles(alternatingComplement, SourceRole::Paired,
                    {ShellRole::Chosen, ShellRole::Chosen, ShellRole::Paired,
                     ShellRole::Paired});

        FixtureView view;
        struct SourceBoundary
        {
            qint64 frame;
            bool paired;
        };
        const std::array<SourceBoundary, 12> boundaries{{
            {0, false},   {1, false},   {59, false},  {60, true},
            {61, true},   {119, true},  {120, false}, {179, false},
            {180, true},  {599, true},  {600, false}, {601, false},
        }};
        for (int index = 0; index < Colors::paletteSize; ++index) {
            view.setChosenColorIndex(index);
            const QColor chosen = Colors::chosenColor(index);
            const QColor paired = Colors::complementaryColor(index);
            QCOMPARE(view.chosenColor(), chosen);
            QCOMPARE(view.complementaryColor(), paired);
            view.setAlternatingEnabled(true);
            for (const auto &boundary : boundaries) {
                view.setSimulationFrame(boundary.frame);
                QCOMPARE(view.jelenpontColor(), boundary.paired ? paired : chosen);
            }
            view.setSimulationFrame(-10);
            QCOMPARE(view.jelenpontColor(), chosen);
            view.setSimulationFrame(700);
            QCOMPARE(view.jelenpontColor(), chosen);
            view.setSimulationFrame(-60);
            QCOMPARE(view.jelenpontColor(), chosen);
            view.setSimulationFrame(-180);
            QCOMPARE(view.jelenpontColor(), chosen);
            view.setAlternatingEnabled(false);
            view.setSimulationFrame(60);
            QCOMPARE(view.jelenpontColor(), chosen);
            view.setSimulationFrame(90);
            QCOMPARE(view.jelenpontColor(), chosen);
        }
    }
    void resolutionFormsAppearanceAndPreview()
    {
        // AV forms hold for the emitted geometry at every resolution level (REQ-19, REQ-20).
        for (int level : {1, 2, 5, 10}) {
            for (double av : {0.0, 0.5, 1.0, 2.0}) {
                const auto geometry = simulationGeometry(180, av, level); // t = 3
                QCOMPARE(int(geometry.waves.size()), 3 * level);
                QVERIFY(near(geometry.sourceX, av * 3.0));
                for (const auto &wave : geometry.waves) {
                    QVERIFY(near(wave.centerX, av * wave.emissionTime));
                    QVERIFY(near(wave.radius, 3.0 - wave.emissionTime));
                    if (av == 0.0)
                        QVERIFY(near(wave.centerX, 0.0));
                    if (av == 1.0)
                        QVERIFY(near(wave.centerX + wave.radius, geometry.sourceX));
                    if (av > 1.0)
                        QVERIFY(wave.centerX + wave.radius < geometry.sourceX);
                }
                if (av == 0.5 || av == 2.0) {
                    const auto &outer = geometry.waves[0];
                    const auto &inner = geometry.waves[1];
                    const double forwardGap =
                        (outer.centerX + outer.radius) - (inner.centerX + inner.radius);
                    const double trailingGap =
                        (inner.centerX - inner.radius) - (outer.centerX - outer.radius);
                    if (av < 1.0)
                        QVERIFY(forwardGap < trailingGap);
                    else
                        QVERIFY(inner.centerX - outer.centerX > outer.radius - inner.radius);
                }
            }
        }

        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        const QColor background = view.frame()->background;
        const QPointF center(view.width() / 2.0, view.height() / 2.0);
        const double unit = 60.0 / dpr;
        constexpr int chosenIndex = 3;
        view.setChosenColorIndex(chosenIndex);
        view.setAv(0.0);
        const QPointF accumulatedPoint = center + QPointF(10, 0);
        const QPointF innerPoint = center + QPointF(4.0 / dpr, 0);
        const auto expectedComposite = [&](const SimulationGeometry &geometry, const QPointF &point,
                                           bool alternating, bool complementaryDisplay) {
            const auto scene = view.frame().value();
            int channels[3]{background.red(), background.green(), background.blue()};
            for (auto it = geometry.waves.crbegin(); it != geometry.waves.crend(); ++it) {
                const ImpulseRendering rendering =
                    impulseRendering(*it, alternating, chosenIndex, complementaryDisplay);
                if (!rendering.rendered)
                    continue;
                const double radius = it->radius * horizontalScale(view);
                if (radius <= 0)
                    continue;
                const QPointF shellCenter =
                    projectLogical(view, QVector3D(static_cast<float>(it->centerX), 0.0f, 0.0f));
                const double nx = (point.x() - shellCenter.x()) / radius;
                const double ny = -(point.y() - shellCenter.y()) / radius;
                if (nx * nx + ny * ny > 1.0)
                    continue;
                const double nz = std::sqrt(std::max(0.0, 1.0 - nx * nx - ny * ny));
                const QVector3D centerWorld(static_cast<float>(it->centerX), 0.0f, 0.0f);
                const QVector3D light = scene.worldToView
                                            .mapVector(scene.lightPositionWorld - centerWorld)
                                            .normalized();
                const double shade =
                    0.64 + 0.36 * std::clamp(double(light.x()) * nx + double(light.y()) * ny +
                                                 double(light.z()) * nz,
                                             -1.0, 1.0);
                const int colorChannels[3]{rendering.color.red(), rendering.color.green(),
                                           rendering.color.blue()};
                for (int channel = 0; channel < 3; ++channel) {
                    const int premultiplied =
                        qRound(qRound(colorChannels[channel] * shade) * 51.0 / 255.0);
                    channels[channel] = premultiplied + qRound(channels[channel] * 204.0 / 255.0);
                }
            }
            return QColor(channels[0], channels[1], channels[2]);
        };
        const auto checkComposite = [&](const QImage &image, const SimulationGeometry &geometry,
                                        const QPointF &point, bool alternating,
                                        bool complementaryDisplay, const char *label) {
            const QPoint pixel(qRound(point.x() * dpr), qRound(point.y() * dpr));
            const QColor actual = image.pixelColor(pixel);
            const QPointF pixelCenter((pixel.x() + 0.5) / dpr, (pixel.y() + 0.5) / dpr);
            const QColor expected =
                expectedComposite(geometry, pixelCenter, alternating, complementaryDisplay);
            const int error = std::max({std::abs(actual.red() - expected.red()),
                                        std::abs(actual.green() - expected.green()),
                                        std::abs(actual.blue() - expected.blue())});
            QVERIFY2(error <= 2,
                     qPrintable(QStringLiteral("%1: actual (%2,%3,%4) expected (%5,%6,%7)")
                                    .arg(QString::fromLatin1(label))
                                    .arg(actual.red())
                                    .arg(actual.green())
                                    .arg(actual.blue())
                                    .arg(expected.red())
                                    .arg(expected.green())
                                    .arg(expected.blue())));
        };
        int previousGreen = -1;
        for (int level : {1, 2, 5, 10}) {
            view.setResolution(level);
            view.setSimulationFrame(60); // t = 1: outer radius unit, N concentric shells
            const auto scene = view.frame();
            QVERIFY(scene && !scene->shadowsEnabled);
            QCOMPARE(scene->lightPositionWorld, QVector3D(4, 6, 8));
            checkProjection(view);
            const QImage image = view.grab().toImage();
            const auto geometry = simulationGeometry(60, 0.0, level);
            const double ring = unit * (1.0 - 0.5 / level);
            const QPointF brightPoint = center + QPointF(0.6 * ring, -0.8 * ring);
            const QPointF dimPoint = center + QPointF(-0.6 * ring, 0.8 * ring);
            const auto pixelCenter = [&](const QPointF &point) {
                const QPoint pixel(qRound(point.x() * dpr), qRound(point.y() * dpr));
                return QPointF((pixel.x() + 0.5) / dpr, (pixel.y() + 0.5) / dpr);
            };
            const QColor bright = colorAtLogical(image, brightPoint, dpr);
            const QColor dim = colorAtLogical(image, dimPoint, dpr);
            const QColor chosen = view.chosenColor();
            QVERIFY(shellColorMatches(bright, background, chosen));
            QVERIFY(shellColorMatches(dim, background, chosen));
            QVERIFY(bright.green() > dim.green());
            // Each isolated outer shell renders at 20% opacity from the light it receives.
            const auto &outer = geometry.waves.front();
            const double outerRadius = outer.radius * unit;
            const auto expectedShade = [&](const QPointF &point) {
                const double nx = (point.x() - center.x()) / outerRadius;
                const double ny = -(point.y() - center.y()) / outerRadius;
                const double nz = std::sqrt(std::max(0.0, 1.0 - nx * nx - ny * ny));
                const QVector3D centerWorld(static_cast<float>(outer.centerX), 0.0f, 0.0f);
                const QVector3D light =
                    scene->worldToView.mapVector(scene->lightPositionWorld - centerWorld).normalized();
                return 0.64 + 0.36 * std::clamp(double(light.x()) * nx + double(light.y()) * ny +
                                                    double(light.z()) * nz,
                                                -1.0, 1.0);
            };
            const double brightFactor = shellOpacityFactor(bright, background, chosen);
            const double dimFactor = shellOpacityFactor(dim, background, chosen);
            QVERIFY2(std::abs(brightFactor - 0.2 * expectedShade(pixelCenter(brightPoint))) < 0.006,
                     qPrintable(QStringLiteral("level %1 bright opacity %2").arg(level).arg(brightFactor)));
            QVERIFY2(std::abs(dimFactor - 0.2 * expectedShade(pixelCenter(dimPoint))) < 0.006,
                     qPrintable(QStringLiteral("level %1 dim opacity %2").arg(level).arg(dimFactor)));
            checkComposite(image, geometry, accumulatedPoint, false, false, "visible accumulation");
            checkComposite(image, geometry, innerPoint, false, false, "inner shell accumulation");
            const int inner = colorAtLogical(image, accumulatedPoint, dpr).green();
            QVERIFY(inner > previousGreen);
            previousGreen = inner;
            // Zoomed-out outline leaves the viewport while its surface still covers the corner.
            view.setSimulationFrame(60);
            const QPointF corner(view.width() - 12.0, 12.0);
            QCOMPARE(colorAtLogical(view.grab().toImage(), corner, dpr), background);
            scroll(view, {0, 3840});
            QVERIFY(unit * 16.0 > std::hypot(view.width() / 2.0, view.height() / 2.0));
            const QImage zoomedImage = view.grab().toImage();
            QVERIFY(colorDistance(colorAtLogical(zoomedImage, corner, dpr), background) > 5);
            checkComposite(zoomedImage, geometry, accumulatedPoint, false, false,
                           "zoomed surface persistence");
            scroll(view, {0, -3840});
            QCOMPARE(colorAtLogical(view.grab().toImage(), corner, dpr), background);
            // Overlapping visible and complementary shells compose with the same opacity rule.
            view.setSimulationFrame(90); // t = 1.5: visible [0, 1] and complementary [1, 2]
            view.setAlternatingEnabled(true);
            view.setComplementaryDisplayEnabled(true);
            const auto mixedGeometry = simulationGeometry(90, 0.0, level);
            bool hasChosen = false;
            bool hasComplementary = false;
            for (const auto &wave : mixedGeometry.waves) {
                const ImpulseRendering rendering =
                    impulseRendering(wave, true, chosenIndex, true);
                if (!rendering.rendered)
                    continue;
                hasChosen = hasChosen || rendering.color == chosen;
                hasComplementary = hasComplementary || rendering.color == view.complementaryColor();
            }
            QVERIFY(hasChosen && hasComplementary);
            checkComposite(view.grab().toImage(), mixedGeometry, accumulatedPoint, true, true,
                           "visible and complementary accumulation");
            scroll(view, {0, 3840});
            checkComposite(view.grab().toImage(), mixedGeometry, accumulatedPoint, true, true,
                           "zoomed visible and complementary persistence");
            scroll(view, {0, -3840});
            view.setAlternatingEnabled(false);
            view.setComplementaryDisplayEnabled(false);
        }

        // Each sphere is lit from its own center: at AV 8*N the second shell is isolated at
        // x = 8; its measured opacity factor must match light derived from that center, and
        // must still match after orbit updates the view-space light direction (REQ-15).
        FixtureView lighting;
        lighting.resize(1200, 400);
        lighting.show();
        QVERIFY(QTest::qWaitForWindowExposed(&lighting));
        const double lightingDpr = lighting.devicePixelRatioF();
        const QColor lightingBackground = lighting.frame()->background;
        const int zoomAngle = qRound(960.0 * std::log2(lightingDpr));
        if (zoomAngle != 0)
            scroll(lighting, {0, zoomAngle});
        for (int level : {1, 2, 5, 10}) {
            const int frame = qRound(114.0 / level);
            const double av = 8.0 * level;
            lighting.setResolution(level);
            lighting.setAv(av);
            lighting.setSimulationFrame(frame);
            const auto geometry = simulationGeometry(frame, av, level);
            QCOMPARE(int(geometry.waves.size()), 2);
            const auto &shell = geometry.waves[1];
            QVERIFY(near(shell.centerX, 8.0));
            const auto shadingError = [&](const WaveGeometry &litShell, const QColor &color) {
                const double shellRadius = litShell.radius * horizontalScale(lighting);
                const auto scene = lighting.frame();
                const QVector3D centerWorld(static_cast<float>(litShell.centerX), 0.0f, 0.0f);
                const QVector3D light =
                    scene->worldToView.mapVector(scene->lightPositionWorld - centerWorld).normalized();
                const QPointF shellCenter = projectLogical(lighting, centerWorld);
                const QPointF requested = shellCenter + QPointF(-0.5 * shellRadius, 0);
                const QPoint samplePixel(qRound(requested.x() * lightingDpr),
                                         qRound(requested.y() * lightingDpr));
                const QPointF sample((samplePixel.x() + 0.5) / lightingDpr,
                                     (samplePixel.y() + 0.5) / lightingDpr);
                const double nx = (sample.x() - shellCenter.x()) / shellRadius;
                const double ny = -(sample.y() - shellCenter.y()) / shellRadius;
                const double nz = std::sqrt(std::max(0.0, 1.0 - nx * nx - ny * ny));
                const double shade =
                    0.64 + 0.36 * std::clamp(double(light.x()) * nx + double(light.y()) * ny +
                                                 double(light.z()) * nz,
                                             -1.0, 1.0);
                const QColor pixel = lighting.grab().toImage().pixelColor(samplePixel);
                return std::abs(shellOpacityFactor(pixel, lightingBackground, color) - 0.2 * shade);
            };
            QVERIFY(shadingError(shell, lighting.chosenColor()) < 0.006);
            const QImage beforeOrbit = lighting.grab().toImage();
            QTest::mousePress(&lighting, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&lighting, {120, 20});
            QTest::mouseRelease(&lighting, Qt::LeftButton, {}, {120, 20});
            QVERIFY(lighting.grab().toImage() != beforeOrbit);
            QVERIFY(shadingError(shell, lighting.chosenColor()) < 0.006);
            QCOMPARE(lighting.frame()->lightPositionWorld, QVector3D(4, 6, 8));
            QVERIFY(!lighting.frame()->shadowsEnabled);
            QTest::mousePress(&lighting, Qt::LeftButton, {}, {120, 20});
            QTest::mouseMove(&lighting, {20, 20});
            QTest::mouseRelease(&lighting, Qt::LeftButton, {}, {20, 20});

            // A complementary impulse sphere is lit and orbit-updated from its own center too.
            lighting.setAlternatingEnabled(true);
            lighting.setComplementaryDisplayEnabled(true);
            const int complementaryFrame =
                level == 1 ? 114 : 60 + qRound(114.0 / level);
            const double complementaryAv =
                level == 1 ? 8.0 : 8.0 * level / double(level + 1);
            lighting.setAv(complementaryAv);
            lighting.setSimulationFrame(complementaryFrame);
            const auto complementaryGeometry =
                simulationGeometry(complementaryFrame, complementaryAv, level);
            const auto &complementaryShell = complementaryGeometry.waves.back();
            QVERIFY(near(complementaryShell.centerX, 8.0));
            QCOMPARE(impulseRendering(complementaryShell, true, lighting.chosenColorIndex(), true).color,
                     lighting.complementaryColor());
            QVERIFY(shadingError(complementaryShell, lighting.complementaryColor()) < 0.006);
            const QImage beforeComplementaryOrbit = lighting.grab().toImage();
            QTest::mousePress(&lighting, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&lighting, {120, 20});
            QTest::mouseRelease(&lighting, Qt::LeftButton, {}, {120, 20});
            QVERIFY(lighting.grab().toImage() != beforeComplementaryOrbit);
            QVERIFY(shadingError(complementaryShell, lighting.complementaryColor()) < 0.006);
            QCOMPARE(lighting.frame()->lightPositionWorld, QVector3D(4, 6, 8));
            QVERIFY(!lighting.frame()->shadowsEnabled);
            QTest::mousePress(&lighting, Qt::LeftButton, {}, {120, 20});
            QTest::mouseMove(&lighting, {20, 20});
            QTest::mouseRelease(&lighting, Qt::LeftButton, {}, {20, 20});
            lighting.setAlternatingEnabled(false);
            lighting.setComplementaryDisplayEnabled(false);
        }

        // The t = 0 preview is independent of the resolution level (REQ-18).
        FixtureView preview;
        preview.resize(500, 400);
        preview.show();
        QVERIFY(QTest::qWaitForWindowExposed(&preview));
        preview.setAv(0.5);
        preview.setChosenColorIndex(2);
        QImage referencePreview;
        for (int level : {1, 2, 5, 10}) {
            preview.setResolution(level);
            const QImage image = preview.grab().toImage();
            if (level == 1)
                referencePreview = image;
            else
                QCOMPARE(image, referencePreview);
            QCOMPARE(preview.previewCircles().size(), 4);
        }
    }
    void paletteDefinition()
    {
        const auto &palette = Colors::palette();
        QCOMPARE(static_cast<int>(palette.size()), 10);
        const std::array<const char *, 10> names{
            "Turquoise", "Sky blue", "Azure", "Violet", "Rose",
            "Coral", "Orange", "Amber", "Lime", "Mint"};
        const std::array<const char *, 10> hexes{
            "#40E0D0", "#17C4FE", "#1D8DFF", "#BD62FE", "#F852B4",
            "#FF5263", "#FF6C05", "#E8C122", "#C5F716", "#39EF90"};
        const QColor background(3, 5, 12);
        for (int i = 0; i < 10; ++i) {
            QCOMPARE(palette[static_cast<std::size_t>(i)].name, QString::fromUtf8(names[static_cast<std::size_t>(i)]));
            QCOMPARE(palette[static_cast<std::size_t>(i)].hex, QString::fromUtf8(hexes[static_cast<std::size_t>(i)]));
            QCOMPARE(palette[static_cast<std::size_t>(i)].color, QColor(hexes[static_cast<std::size_t>(i)]));
            QCOMPARE(Colors::normalizeIndex(i), i);
            QCOMPARE(Colors::entry(i).color, palette[static_cast<std::size_t>(i)].color);
            QCOMPARE(Colors::chosenColor(i), palette[static_cast<std::size_t>(i)].color);
            QVERIFY(palette[static_cast<std::size_t>(i)].color != background);
            QVERIFY(contrastRatio(palette[static_cast<std::size_t>(i)].color, background) >= 4.5);
            const QColor lit = compositeOver(background, palette[static_cast<std::size_t>(i)].color, 0.2);
            const QColor dim = compositeOver(background, palette[static_cast<std::size_t>(i)].color, 0.2 * 0.64);
            QVERIFY(contrastRatio(lit, background) >= 1.05);
            QVERIFY(contrastRatio(dim, background) >= 1.05);
        }
        for (int i = 0; i < 10; ++i) {
            const int partner = Colors::complementaryIndex(i);
            QCOMPARE(partner, (i + 5) % 10);
            QCOMPARE(Colors::complementaryIndex(partner), i);
            QCOMPARE(Colors::complementaryColor(i), palette[static_cast<std::size_t>(partner)].color);
            QCOMPARE(Colors::complementaryName(i), palette[static_cast<std::size_t>(partner)].name);
            QVERIFY(palette[static_cast<std::size_t>(i)].color != palette[static_cast<std::size_t>(partner)].color);
            QVERIFY(hueDistanceDegrees(palette[static_cast<std::size_t>(i)].color,
                                       palette[static_cast<std::size_t>(partner)].color) >= 120.0);
            for (int j = i + 1; j < 10; ++j)
                QVERIFY(palette[static_cast<std::size_t>(i)].color != palette[static_cast<std::size_t>(j)].color);
        }
        for (int invalid : {std::numeric_limits<int>::min(), -1000, -1, 10, 11, 1000, std::numeric_limits<int>::max()}) {
            QCOMPARE(Colors::normalizeIndex(invalid), 0);
            QCOMPARE(Colors::complementaryIndex(invalid), 5);
            QCOMPARE(Colors::chosenColor(invalid), QColor(0x40, 0xE0, 0xD0));
            QCOMPARE(Colors::complementaryColor(invalid), QColor(0xFF, 0x52, 0x63));
        }
        QCOMPARE(Colors::defaultIndex, 0);
        QCOMPARE(Colors::chosenColor(Colors::defaultIndex), QColor(0x40, 0xE0, 0xD0));
        QCOMPARE(Colors::complementaryColor(Colors::defaultIndex), QColor(0xFF, 0x52, 0x63));
        QCOMPARE(Colors::chosenName(Colors::defaultIndex), QStringLiteral("Turquoise"));
        QCOMPARE(Colors::complementaryName(Colors::defaultIndex), QStringLiteral("Coral"));
    }
    void paletteRenderingAtRest()
    {
        FixtureView view;
        view.resize(320, 240);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        const QColor background = view.frame()->background;

        for (int i = 0; i < 10; ++i) {
            view.setChosenColorIndex(i);
            QCOMPARE(view.chosenColor(), Colors::palette()[static_cast<std::size_t>(i)].color);
            QCOMPARE(view.complementaryColor(), Colors::complementaryColor(i));
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 0.0);
            const QImage image = view.grab().toImage();
            const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
            QCOMPARE(image.pixelColor(center), view.chosenColor());
            for (const QPoint offset : {QPoint(2, 0), QPoint(-2, 0), QPoint(0, 2), QPoint(0, -2)}) {
                const QColor pixel = image.pixelColor(center + offset);
                QVERIFY(colorDistance(pixel, background) > 10);
            }
            for (const QPoint offset : {QPoint(5, 0), QPoint(-5, 0), QPoint(0, 5), QPoint(0, -5)}) {
                const QColor pixel = image.pixelColor(center + offset);
                QVERIFY(colorDistance(pixel, background) <= 4);
            }
        }

        view.setChosenColorIndex(7);
        const QColor amber(0xE8, 0xC1, 0x22);
        for (int delta : {0, 960, -1920, 500000, -500000}) {
            scroll(view, {0, delta});
            const QImage image = view.grab().toImage();
            const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
            QCOMPARE(image.pixelColor(center), amber);
            for (const QPoint offset : {QPoint(2, 0), QPoint(-2, 0), QPoint(0, 2), QPoint(0, -2)}) {
                const QColor pixel = image.pixelColor(center + offset);
                QVERIFY(colorDistance(pixel, background) > 10);
            }
            for (const QPoint offset : {QPoint(5, 0), QPoint(-5, 0), QPoint(0, 5), QPoint(0, -5)}) {
                const QColor pixel = image.pixelColor(center + offset);
                QVERIFY(colorDistance(pixel, background) <= 4);
            }
        }

        scroll(view, {0, -1000000});
        for (int index : {0, 1, 5, 7}) {
            view.setChosenColorIndex(index);
            QCOMPARE(view.simulationFrame(), 0);
            QCOMPARE(view.av(), 0.0);
            const QImage image = view.grab().toImage();
            const QPointF top = previewTopPoint(view, 0.0);
            const QColor peak = strongestPixelNear(image, top, dpr, background);
            const QColor chosen = view.chosenColor();
            const int deltas[3] = {chosen.red() - background.red(),
                                   chosen.green() - background.green(),
                                   chosen.blue() - background.blue()};
            int channel = 0;
            for (int c = 1; c < 3; ++c) {
                if (std::abs(deltas[c]) > std::abs(deltas[channel]))
                    channel = c;
            }
            const auto channelValue = [](const QColor &color, int c) {
                return c == 0 ? color.red() : (c == 1 ? color.green() : color.blue());
            };
            const int peakValue = channelValue(peak, channel);
            const int baseValue = channelValue(background, channel);
            const int chosenValue = channelValue(chosen, channel);
            const int delta = chosenValue - baseValue;
            QVERIFY(delta != 0);
            const double alpha = double(peakValue - baseValue) / double(delta);
            QVERIFY(alpha >= 0.52 && alpha <= 0.70);
            const QColor expectedChosen = compositeOver(background, chosen, 166.0 / 255.0);
            const QColor expectedComplement = compositeOver(background, view.complementaryColor(), 166.0 / 255.0);
            QVERIFY(colorDistance(peak, expectedChosen) < colorDistance(peak, expectedComplement));
        }
    }
    void jelenpontPhaseColorAndBoundary()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setResolution(2);
        view.setAlternatingEnabled(true);
        view.setAv(0.0);
        view.setChosenColorIndex(1); // Sky blue chosen, Orange paired complementary
        const QColor chosen = view.chosenColor();
        const QColor complementary = view.complementaryColor();
        QVERIFY(chosen != complementary);

        const auto centerPixel = [&] {
            const QImage image = view.grab().toImage();
            return image.pixelColor(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
        };

        struct PhaseCase
        {
            qint64 frame;
            QColor color;
        };
        const PhaseCase cases[] = {
            {0, chosen}, {1, chosen}, {59, chosen}, {60, complementary},
            {61, complementary}, {119, complementary}, {120, chosen},
            {179, chosen}, {180, complementary}, {181, complementary}, {599, complementary}, {600, chosen}};
        for (const auto &c : cases) {
            view.setSimulationFrame(c.frame);
            QCOMPARE(view.jelenpontColor(), c.color);
            QCOMPARE(centerPixel(), c.color);
        }

        // Bounded simulation time clamps beyond the held endpoint and below zero.
        view.setSimulationFrame(700);
        QCOMPARE(view.jelenpontColor(), chosen);
        view.setSimulationFrame(-10);
        QCOMPARE(view.jelenpontColor(), chosen);

        // Disabling alternating existence keeps the chosen color in every phase.
        view.setAlternatingEnabled(false);
        for (qint64 frame : {0, 60, 90, 180, 600}) {
            view.setSimulationFrame(frame);
            QCOMPARE(view.jelenpontColor(), chosen);
            QCOMPARE(centerPixel(), chosen);
        }

        // The phase color is independent of resolution level.
        view.setAlternatingEnabled(true);
        view.setSimulationFrame(90);
        for (int level : {1, 2, 5, 10}) {
            view.setResolution(level);
            QCOMPARE(view.jelenpontColor(), complementary);
            QCOMPARE(centerPixel(), complementary);
        }

        // The jelenpont stays visible, cursor-responsive and clickable in the
        // complementary phase with complementary display disabled.
        view.setResolution(2);
        view.setPhase(RunPhase::Running);
        view.setSimulationFrame(90);
        view.setAv(0.0);
        QCOMPARE(view.jelenpontColor(), complementary);
        QCOMPARE(centerPixel(), complementary);
        QVERIFY(view.previewCircles().isEmpty());
        const QPoint center(view.width() / 2, view.height() / 2);
        QTest::mouseMove(&view, center);
        QCOMPARE(view.cursor().shape(), Qt::PointingHandCursor);
        auto *popup = view.findChild<QWidget *>("source-popup");
        QVERIFY(popup && !popup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, center);
        QVERIFY(popup->isVisible());
        QCOMPARE(view.jelenpontColor(), complementary);
        QCOMPARE(centerPixel(), complementary);

        view.setPhase(RunPhase::Paused);
        QVERIFY(!popup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, center);
        QVERIFY(popup->isVisible());
        QCOMPARE(view.jelenpontColor(), complementary);
        QCOMPARE(centerPixel(), complementary);
    }
    void phaseImpulseRenderingAndOmission()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        view.setChosenColorIndex(1); // Sky blue chosen, Orange paired complementary
        view.setAv(2.0);
        const QColor background = view.frame()->background;
        const auto sample = [&](const QImage &image, double worldX) {
            return colorAtLogical(image, projectLogical(view, QVector3D(float(worldX), 0, 0)), dpr);
        };
        // A fresh view configured with the chosen color before its first paint is an
        // exact reference for the recolored surface, independent of the palette pair.
        FixtureView reference;
        reference.resize(500, 400);
        reference.setChosenColorIndex(1);
        reference.setAv(2.0);
        const auto referenceImage = [&](int level, bool alternating, qint64 frame) {
            reference.setResolution(level);
            reference.setAlternatingEnabled(alternating);
            reference.setSimulationFrame(frame);
            reference.setPhase(frame == finalFrame ? RunPhase::Held : RunPhase::Running);
            return reference.grab().toImage();
        };

        view.setPhase(RunPhase::Running);
        for (int level : {2, 5, 10}) {
            view.setResolution(level);
            view.setAlternatingEnabled(true);

            // Before the first complementary impulse begins, every emitted visible sphere renders
            // identically whether alternating existence is enabled or disabled.
            view.setSimulationFrame(54); // t = 0.9
            const QImage alternating = view.grab().toImage();
            QCOMPARE(alternating, referenceImage(level, true, 54));
            view.setAlternatingEnabled(false);
            const QImage continuous = view.grab().toImage();
            QCOMPARE(alternating, continuous);
            QCOMPARE(continuous, referenceImage(level, false, 54));
            view.setAlternatingEnabled(true);

            // Shared boundary at e = 1 renders once in the chosen color as the inner boundary
            // of visible impulse [0, 1], while the jelenpont is already in its complementary phase.
            view.setSimulationFrame(63); // t = 1.05
            const QImage boundary = view.grab().toImage();
            const QImage referenceBoundary = referenceImage(level, true, 63);
            const QColor boundaryPixel = sample(boundary, 2.0);
            QVERIFY(colorDistance(boundaryPixel, background) > 5);
            QCOMPARE(boundaryPixel, sample(referenceBoundary, 2.0));
            QCOMPARE(boundary, referenceBoundary);

            // At t = 1.6 the newest complementary interior sphere is omitted; the same point
            // renders in the chosen color when alternating existence is disabled.
            view.setSimulationFrame(96);
            const double omittedX = level == 2 ? 3.0 : (level == 5 ? 2.85 : 3.03);
            const QImage complementDisabled = view.grab().toImage();
            QCOMPARE(sample(complementDisabled, omittedX), background);
            QCOMPARE(complementDisabled, referenceImage(level, true, 96));
            view.setAlternatingEnabled(false);
            const QImage continuousComplement = view.grab().toImage();
            const QImage referenceContinuous = referenceImage(level, false, 96);
            const QColor renderedInterior = sample(continuousComplement, omittedX);
            QVERIFY(colorDistance(renderedInterior, background) > 5);
            QCOMPARE(renderedInterior, sample(referenceContinuous, omittedX));
            QCOMPARE(continuousComplement, referenceContinuous);
            view.setAlternatingEnabled(true);
        }

        // At the held t = 10 endpoint: N = 1 alternates identically to continuous emission;
        // N > 1 renders fewer spheres when alternating existence is enabled, and every rendered
        // sphere matches a fresh render using the chosen color only.
        const QPoint shellSample(qRound(static_cast<double>(view.width()) * view.devicePixelRatioF() / 2.0),
                                 qRound(static_cast<double>(view.height()) * view.devicePixelRatioF() / 2.0));
        for (int level : {1, 2, 5, 10}) {
            view.setResolution(level);
            view.setSimulationFrame(600);
            view.setPhase(RunPhase::Held);
            view.setAlternatingEnabled(false);
            const QImage continuous = view.grab().toImage();
            const QImage referenceContinuous = referenceImage(level, false, 600);
            QCOMPARE(continuous, referenceContinuous);
            QVERIFY(colorDistance(continuous.pixelColor(shellSample), background) > 5);
            QCOMPARE(continuous.pixelColor(shellSample), referenceContinuous.pixelColor(shellSample));

            view.setAlternatingEnabled(true);
            const QImage alternating = view.grab().toImage();
            const QImage referenceAlternating = referenceImage(level, true, 600);
            QCOMPARE(alternating, referenceAlternating);
            QVERIFY(colorDistance(alternating.pixelColor(shellSample), background) > 5);
            QCOMPARE(alternating.pixelColor(shellSample), referenceAlternating.pixelColor(shellSample));
            if (level == 1)
                QCOMPARE(alternating, continuous);
            else
                QVERIFY(alternating != continuous);
        }
        QCOMPARE(view.jelenpontColor(), view.chosenColor());

        // Every omitted complementary interior is absent (background) with complementary
        // display disabled and paired-colored with display enabled, sampled at its freshly
        // emitted, exposed center. Shared integer boundaries render chosen when disabled
        // and in the starting impulse's category color when enabled (REQ-21, REQ-50).
        {
            FixtureView isolated;
            isolated.show();
            QVERIFY(QTest::qWaitForWindowExposed(&isolated));
            const double dpr = isolated.devicePixelRatioF();
            constexpr int isolatedIndex = 1; // Sky blue chosen, Orange paired complementary
            const QColor chosen = Colors::chosenColor(isolatedIndex);
            const QColor paired = Colors::complementaryColor(isolatedIndex);
            const double av = 2.0;
            isolated.setChosenColorIndex(isolatedIndex);
            isolated.setAv(av);
            isolated.setAlternatingEnabled(true);
            isolated.setPhase(RunPhase::Running);
            const auto configureTarget = [&](int level, qint64 frame, const WaveGeometry &target) {
                const double radiusPhysical = target.radius * 60.0;
                const int physicalWidth =
                    2 * (qCeil(std::abs(target.centerX) * 60.0) + qCeil(radiusPhysical) + 24);
                const int physicalHeight =
                    qMax(64, 2 * (qCeil(radiusPhysical) + 24));
                isolated.resize(qCeil(physicalWidth / dpr), qCeil(physicalHeight / dpr));
                QCoreApplication::processEvents();
                isolated.setResolution(level);
                isolated.setSimulationFrame(frame);
                isolated.setPhase(RunPhase::Running);
            };

            for (int level : {2, 5, 10}) {
                const int intervalFrames = framesPerSecond / level;
                const int deltaFrames = (4 * intervalFrames) / 5;
                for (int a = 1; a < 10; a += 2) {
                    for (int j = 1; j < level; ++j) {
                        const qint64 frame =
                            qint64(a) * framesPerSecond + j * intervalFrames + deltaFrames;
                        const auto geometry = simulationGeometry(frame, av, level);
                        const auto &target = geometry.waves.back();
                        QCOMPARE(target.emission, qint64(a) * level + j);
                        QCOMPARE(target.resolution, level);
                        configureTarget(level, frame, target);
                        const QPointF center =
                            projectLogical(isolated, QVector3D(float(target.centerX), 0.0f, 0.0f));
                        const QColor background = isolated.frame()->background;
                        isolated.setComplementaryDisplayEnabled(false);
                        QCOMPARE(grabbedColorAt(isolated, center), background);
                        isolated.setComplementaryDisplayEnabled(true);
                        const QColor rendered = grabbedColorAt(isolated, center);
                        QVERIFY2(shellColorMatches(rendered, background, paired),
                                 qPrintable(QStringLiteral("level %1 frame %2 paired pixel (%3,%4,%5)")
                                                .arg(level)
                                                .arg(frame)
                                                .arg(rendered.red())
                                                .arg(rendered.green())
                                                .arg(rendered.blue())));
                        QVERIFY(!shellColorMatches(rendered, background, chosen));
                    }
                }
            }

            for (int level : {1, 2, 5, 10}) {
                const int intervalFrames = framesPerSecond / level;
                const int deltaFrames = (4 * intervalFrames) / 5;
                for (int boundary = 0; boundary < 10; ++boundary) {
                    const qint64 frame =
                        qint64(boundary) * framesPerSecond + deltaFrames;
                    const auto geometry = simulationGeometry(frame, av, level);
                    const auto &target = geometry.waves.back();
                    QCOMPARE(target.emission, qint64(boundary) * level);
                    QCOMPARE(target.resolution, level);
                    QVERIFY(near(target.emissionTime, double(boundary)));
                    configureTarget(level, frame, target);
                    const QPointF center =
                        projectLogical(isolated, QVector3D(float(target.centerX), 0.0f, 0.0f));
                    const QColor background = isolated.frame()->background;
                    isolated.setComplementaryDisplayEnabled(false);
                    const QColor disabledPixel = grabbedColorAt(isolated, center);
                    QVERIFY2(shellColorMatches(disabledPixel, background, chosen),
                             qPrintable(QStringLiteral("disabled boundary level %1 a %2 (%3,%4,%5)")
                                            .arg(level)
                                            .arg(boundary)
                                            .arg(disabledPixel.red())
                                            .arg(disabledPixel.green())
                                            .arg(disabledPixel.blue())));
                    QVERIFY(!shellColorMatches(disabledPixel, background, paired));

                    isolated.setComplementaryDisplayEnabled(true);
                    const QColor enabledPixel = grabbedColorAt(isolated, center);
                    const QColor expected = boundary % 2 == 0 ? chosen : paired;
                    const QColor opposite = boundary % 2 == 0 ? paired : chosen;
                    QVERIFY2(shellColorMatches(enabledPixel, background, expected),
                             qPrintable(QStringLiteral("enabled boundary level %1 a %2 (%3,%4,%5)")
                                            .arg(level)
                                            .arg(boundary)
                                            .arg(enabledPixel.red())
                                            .arg(enabledPixel.green())
                                            .arg(enabledPixel.blue())));
                    QVERIFY(!shellColorMatches(enabledPixel, background, opposite));
                }
            }
        }
    }
    void complementaryDisplaySurfaceParity()
    {
        constexpr int chosenIndex = 1; // Sky blue chosen, Orange paired complementary
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        const QColor background(3, 5, 12);
        QVERIFY(chosen != complementary);

        // Compare a shell drawn in the paired complementary color with the same shell
        // drawn in the chosen color at identical geometry: alpha/shading/geometry must
        // match exactly and only the color response may differ.
        const auto verifyColorOnly = [&](const QImage &pairedImage, const QImage &chosenImage,
                                         const QPointF &point, double dpr) {
            const QColor pairedPixel = colorAtLogical(pairedImage, point, dpr);
            const QColor chosenPixel = colorAtLogical(chosenImage, point, dpr);
            QVERIFY(colorDistance(pairedPixel, background) > 5);
            QVERIFY(colorDistance(chosenPixel, background) > 5);
            QVERIFY(pairedPixel != chosenPixel);
            const double pairedFactor =
                double(pairedPixel.red() - background.red()) /
                double(complementary.red() - background.red());
            const double chosenFactor =
                double(chosenPixel.green() - background.green()) /
                double(chosen.green() - background.green());
            QVERIFY(pairedFactor > 0.0 && pairedFactor < 0.25);
            QVERIFY(chosenFactor > 0.0 && chosenFactor < 0.25);
            QVERIFY(std::abs(pairedFactor - chosenFactor) < 0.02);
            const auto predicted = [&](int channel) {
                const int source = channel == 0 ? complementary.red()
                                                : (channel == 1 ? complementary.green() : complementary.blue());
                const int base = channel == 0 ? background.red()
                                              : (channel == 1 ? background.green() : background.blue());
                return base + qRound((source - base) * chosenFactor);
            };
            QVERIFY(std::abs(pairedPixel.red() - predicted(0)) <= 2);
            QVERIFY(std::abs(pairedPixel.green() - predicted(1)) <= 2);
            QVERIFY(std::abs(pairedPixel.blue() - predicted(2)) <= 2);
        };

        // Shared boundary at e = 1 for N = 1 is the outer boundary of complementary
        // impulse [1, 2] and renders in the paired color; with complementary display
        // disabled the same boundary is chosen-colored with unchanged geometry.
        {
            FixtureView view;
            view.resize(500, 400);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const double dpr = view.devicePixelRatioF();
            const double unit = 60.0 / dpr;
            view.setChosenColorIndex(chosenIndex);
            view.setResolution(1);
            view.setAv(2.0);
            view.setAlternatingEnabled(true);
            view.setSimulationFrame(90); // t = 1.5
            view.setPhase(RunPhase::Running);
            view.setComplementaryDisplayEnabled(true);
            const QImage pairedImage = view.grab().toImage();
            const QPointF center = projectLogical(view, QVector3D(2.0f, 0.0f, 0.0f));
            view.setComplementaryDisplayEnabled(false);
            const QImage chosenImage = view.grab().toImage();
            for (const QPointF offset : {QPointF(0, 0), QPointF(0.15 * unit, 0), QPointF(-0.15 * unit, 0),
                                         QPointF(0, 0.15 * unit), QPointF(0, -0.15 * unit)})
                verifyColorOnly(pairedImage, chosenImage, center + offset, dpr);
            const QPointF blank = center + QPointF(0.7 * unit, 0);
            QCOMPARE(colorAtLogical(pairedImage, blank, dpr), background);
            QCOMPARE(colorAtLogical(chosenImage, blank, dpr), background);
        }

        // Complementary interior at e = 1.5 (N = 2) is omitted when complementary
        // display is disabled and rendered with paired-color parity when enabled;
        // alternating-disabled output is identical regardless of the display flag.
        {
            FixtureView view;
            view.resize(900, 400);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const double dpr = view.devicePixelRatioF();
            const double unit = 60.0 / dpr;
            view.setChosenColorIndex(chosenIndex);
            view.setResolution(2);
            view.setAv(3.0);
            view.setAlternatingEnabled(true);
            view.setSimulationFrame(105); // t = 1.75
            view.setPhase(RunPhase::Running);
            view.setComplementaryDisplayEnabled(true);
            const QImage pairedImage = view.grab().toImage();
            const QPointF center = projectLogical(view, QVector3D(4.5f, 0.0f, 0.0f));
            QCOMPARE(colorAtLogical(pairedImage, center + QPointF(-0.5 * unit, 0), dpr), background);
            view.setComplementaryDisplayEnabled(false);
            const QImage omittedImage = view.grab().toImage();
            const auto interiorOffsets = [unit] {
                return QList<QPointF>{QPointF(0, 0), QPointF(0.13 * unit, 0), QPointF(-0.13 * unit, 0),
                                      QPointF(0, 0.13 * unit), QPointF(0, -0.13 * unit)};
            };
            for (const QPointF offset : interiorOffsets())
                QCOMPARE(colorAtLogical(omittedImage, center + offset, dpr), background);
            view.setAlternatingEnabled(false);
            const QImage continuousWithoutFlag = view.grab().toImage();
            view.setComplementaryDisplayEnabled(true);
            const QImage continuousWithFlag = view.grab().toImage();
            QCOMPARE(continuousWithFlag, continuousWithoutFlag);
            for (const QPointF offset : interiorOffsets())
                verifyColorOnly(pairedImage, continuousWithoutFlag, center + offset, dpr);
        }

        // Shared boundary precedence at N = 2: e = 1.5 is paired (inside impulse [1, 2])
        // while e = 2 starts visible impulse [2, 3] and renders chosen.
        {
            FixtureView view;
            view.resize(700, 400);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const double dpr = view.devicePixelRatioF();
            const double unit = 60.0 / dpr;
            view.setChosenColorIndex(chosenIndex);
            view.setResolution(2);
            view.setAv(2.0);
            view.setAlternatingEnabled(true);
            view.setSimulationFrame(135); // t = 2.25
            view.setPhase(RunPhase::Running);
            view.setComplementaryDisplayEnabled(true);
            const QImage enabledImage = view.grab().toImage();
            view.setComplementaryDisplayEnabled(false);
            const QImage omittedImage = view.grab().toImage();
            view.setAlternatingEnabled(false);
            const QImage allChosenImage = view.grab().toImage();
            const QPointF complementaryInterior = projectLogical(view, QVector3D(3.0f, 0.0f, 0.0f));
            const QPointF complementarySample = complementaryInterior + QPointF(0.42 * unit, 0);
            const QPointF visibleBoundary = projectLogical(view, QVector3D(4.0f, 0.0f, 0.0f));
            QCOMPARE(colorAtLogical(omittedImage, complementarySample, dpr), background);
            for (const QPointF offset : {QPointF(0, 0), QPointF(0, 0.13 * unit), QPointF(0, -0.13 * unit),
                                         QPointF(0.07 * unit, 0)})
                verifyColorOnly(enabledImage, allChosenImage, complementarySample + offset, dpr);
            for (const QPointF offset : {QPointF(0, 0), QPointF(0, 0.13 * unit), QPointF(0, -0.13 * unit)})
                QCOMPARE(colorAtLogical(enabledImage, visibleBoundary + offset, dpr),
                         colorAtLogical(allChosenImage, visibleBoundary + offset, dpr));
        }

        // Held endpoint: enabling complementary display changes the rendered surface
        // at every resolution level while the frozen jelenpont stays chosen-colored.
        {
            FixtureView view;
            view.resize(700, 400);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            view.setChosenColorIndex(chosenIndex);
            view.setAv(0.5);
            view.setAlternatingEnabled(true);
            view.setSimulationFrame(600);
            view.setPhase(RunPhase::Held);
            for (int level : {1, 2, 5, 10}) {
                view.setResolution(level);
                view.setComplementaryDisplayEnabled(false);
                const QImage disabled = view.grab().toImage();
                view.setComplementaryDisplayEnabled(true);
                const QImage enabled = view.grab().toImage();
                QVERIFY(enabled != disabled);
                QCOMPARE(view.jelenpontColor(), view.chosenColor());
            }
        }

        // Isolated paired shells across N = 1/2/5/10: densely verify silhouette
        // extent within 1.5 physical pixels and tight opacity/lighting parity, plus
        // rendered chosen and paired categories at the same positive-time frame.
        struct IsolatedCase
        {
            int level;
            qint64 frame;
            double av;
            int targetEmission;
        };
        const IsolatedCase isolatedCases[]{
            {1, 84, 4.0, 1},    // shared boundary e = 1, impulse [1, 2] pair-colored
            {2, 114, 4.0, 3},   // complementary interior e = 1.5
            {5, 108, 6.0, 7},   // complementary interior e = 1.4
            {10, 102, 12.0, 13}, // complementary interior e = 1.3
        };
        FixtureView shellView;
        shellView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&shellView));
        const double dpr = shellView.devicePixelRatioF();
        shellView.setChosenColorIndex(chosenIndex);
        for (const IsolatedCase &item : isolatedCases) {
            const auto geometry = simulationGeometry(item.frame, item.av, item.level);
            QVERIFY(item.targetEmission >= 0 &&
                    item.targetEmission < int(geometry.waves.size()));
            const WaveGeometry &target =
                geometry.waves[static_cast<std::size_t>(item.targetEmission)];
            QCOMPARE(target.emission, qint64(item.targetEmission));
            QCOMPARE(target.resolution, item.level);
            const ImpulseRendering targetRendering =
                impulseRendering(target, true, chosenIndex, true);
            QVERIFY(targetRendering.rendered);
            QCOMPARE(targetRendering.color, complementary);
            const double expectedRadius = target.radius * 60.0;
            const double physicalWidth =
                2.0 * (qCeil(std::abs(target.centerX) * 60.0) + qCeil(expectedRadius) + 28.0);
            const double physicalHeight = 2.0 * (qCeil(expectedRadius) + 28.0);
            shellView.resize(qCeil(physicalWidth / dpr), qCeil(physicalHeight / dpr));
            QCoreApplication::processEvents();
            shellView.setResolution(item.level);
            shellView.setAv(item.av);
            shellView.setSimulationFrame(item.frame);
            shellView.setPhase(RunPhase::Running);
            shellView.setAlternatingEnabled(true);
            shellView.setComplementaryDisplayEnabled(true);
            const QPointF center =
                projectLogical(shellView, QVector3D(float(target.centerX), 0.0f, 0.0f));
            const double halfLogical = (expectedRadius + 12.0) / dpr;
            const int left = qFloor(center.x() - halfLogical);
            const int top = qFloor(center.y() - halfLogical);
            const int right = qCeil(center.x() + halfLogical);
            const int bottom = qCeil(center.y() + halfLogical);
            const QRect region(left, top, right - left + 1, bottom - top + 1);
            QVERIFY(shellView.rect().contains(region));
            const QImage pairedImage = shellView.grab(region).toImage();
            // Physical coordinates relative to the grabbed image's top-left origin;
            // pixel centers sit at i + 0.5 in this coordinate system.
            const QPointF localCenter((center.x() - region.left()) * dpr,
                                      (center.y() - region.top()) * dpr);
            shellView.setAlternatingEnabled(false);
            const QImage chosenImage = shellView.grab(region).toImage();
            const QColor viewBackground = shellView.frame()->background;
            checkRadialShellParity(pairedImage, chosenImage, localCenter, expectedRadius,
                                   viewBackground, complementary, chosen);
            shellView.setAlternatingEnabled(true);

            const double time = item.frame / double(framesPerSecond);
            const QPointF outerPoint =
                projectLogical(shellView, QVector3D(float(-time + 0.12), 0.0f, 0.0f));
            const QColor outerPixel = grabbedColorAt(shellView, outerPoint);
            QVERIFY2(shellColorMatches(outerPixel, viewBackground, chosen),
                     qPrintable(QStringLiteral("level %1 outer chosen pixel (%2,%3,%4)")
                                    .arg(item.level)
                                    .arg(outerPixel.red())
                                    .arg(outerPixel.green())
                                    .arg(outerPixel.blue())));
            QVERIFY(!shellColorMatches(outerPixel, viewBackground, complementary));
            const QColor pairedCenterPixel = grabbedColorAt(shellView, center);
            QVERIFY2(shellColorMatches(pairedCenterPixel, viewBackground, complementary),
                     qPrintable(QStringLiteral("level %1 paired center pixel (%2,%3,%4)")
                                    .arg(item.level)
                                    .arg(pairedCenterPixel.red())
                                    .arg(pairedCenterPixel.green())
                                    .arg(pairedCenterPixel.blue())));
            QVERIFY(!shellColorMatches(pairedCenterPixel, viewBackground, chosen));
        }
    }
    void alternatingBoundariesGapsAndMotion()
    {
        const int levels[]{1, 2, 5, 10};
        constexpr int chosenIndex = 1; // Sky blue chosen, Orange paired complementary
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        QVERIFY(chosen != complementary);

        QList<qint64> sampleFrames;
        for (int unit = 0; unit < 10; ++unit) {
            const qint64 base = unit * framesPerSecond;
            sampleFrames << base << base + 15 << base + 30 << base + 45 << base + 59;
        }
        sampleFrames << finalFrame;

        // Fixed schedule and routing at every phase across t = 0..10 for every level:
        // visible impulses [0,1], [2,3], ... and complementary impulses [1,2], [3,4], ...
        for (int level : levels) {
            for (qint64 frame : sampleFrames) {
                const double av = 0.75;
                checkGeometryAtFrame(frame, av, level);
                const auto geometry = simulationGeometry(frame, av, level);
                const double time = std::clamp<qint64>(frame, 0, finalFrame) / double(framesPerSecond);
                for (const auto &wave : geometry.waves) {
                    QCOMPARE(wave.resolution, level);
                    QVERIFY(near(wave.emissionTime, double(wave.emission) / double(level)));
                    QVERIFY(near(wave.centerX, av * wave.emissionTime));
                    QVERIFY(near(wave.radius, time - wave.emissionTime));
                    QVERIFY(wave.radius > 0.0);
                }
                RenderedTotals offTotals;
                RenderedTotals onTotals;
                checkRenderedImpulses(geometry, true, chosenIndex, false, &offTotals);
                checkRenderedImpulses(geometry, true, chosenIndex, true, &onTotals);
                QCOMPARE(offTotals.chosen, offTotals.rendered);
                QCOMPARE(offTotals.complementary, 0);
                QCOMPARE(onTotals.rendered, int(geometry.waves.size()));
                QCOMPARE(onTotals.chosen + onTotals.complementary, onTotals.rendered);
                if (frame == 0) {
                    QVERIFY(geometry.waves.empty());
                    QCOMPARE(offTotals.rendered, 0);
                }
                // Explicit shared integer boundary check: each boundary belongs to both
                // adjacent impulses and renders once in the starting impulse's color.
                for (qint64 boundary = 0;
                     boundary * level < qint64(geometry.waves.size()); ++boundary) {
                    const auto &wave =
                        geometry.waves[static_cast<std::size_t>(boundary * level)];
                    QVERIFY(near(wave.emissionTime, double(boundary)));
                    const ImpulseRendering off =
                        impulseRendering(wave, true, chosenIndex, false);
                    QVERIFY(off.rendered);
                    QCOMPARE(off.color, chosen);
                    const ImpulseRendering on =
                        impulseRendering(wave, true, chosenIndex, true);
                    QVERIFY(on.rendered);
                    QCOMPARE(on.color, boundary % 2 == 0 ? chosen : complementary);
                }
            }

            // t = 10: exactly 10N positive-radius shells, every shared integer boundary
            // once; each impulse [a, a+1] is represented by N + 1 spheres at a + j/N.
            const double av = 0.75;
            const auto held = simulationGeometry(finalFrame, av, level);
            QCOMPARE(int(held.waves.size()), 10 * level);
            QSet<qint64> emissions;
            for (int k = 0; k < 10 * level; ++k) {
                const auto &wave = held.waves[static_cast<std::size_t>(k)];
                QCOMPARE(wave.emission, qint64(k));
                QCOMPARE(wave.resolution, level);
                QVERIFY(near(wave.emissionTime, double(k) / level));
                QVERIFY(near(wave.centerX, av * wave.emissionTime));
                QVERIFY(near(wave.radius, 10.0 - wave.emissionTime));
                QVERIFY(wave.radius > 0.0);
                QVERIFY(!emissions.contains(wave.emission));
                emissions.insert(wave.emission);
            }
            QVERIFY(!emissions.contains(qint64(10 * level)));

            for (int a = 0; a < 10; ++a) {
                double previousRadius = std::numeric_limits<double>::infinity();
                for (int j = 0; j <= level; ++j) {
                    const double emissionTime = double(a) + double(j) / level;
                    const double expectedRadius = 10.0 - emissionTime;
                    const double expectedCenter = av * emissionTime;
                    const qint64 k = qint64(a) * level + j;
                    if (k < qint64(10 * level)) {
                        const auto &wave = held.waves[static_cast<std::size_t>(k)];
                        QCOMPARE(wave.emission, k);
                        QVERIFY(near(wave.emissionTime, emissionTime));
                        QVERIFY(near(wave.centerX, expectedCenter));
                        QVERIFY(near(wave.radius, expectedRadius));
                        QVERIFY(wave.radius > 0.0);
                    } else {
                        // Only the radius-0 boundary at t = 10 is excluded from the positive set.
                        QCOMPARE(k, qint64(10 * level));
                        QCOMPARE(a, 9);
                        QCOMPARE(j, level);
                        QVERIFY(near(emissionTime, 10.0));
                        QVERIFY(near(expectedRadius, 0.0));
                    }
                    QVERIFY(previousRadius > expectedRadius);
                    previousRadius = expectedRadius;
                }
            }

            RenderedTotals offTotals;
            checkRenderedImpulses(held, true, chosenIndex, false, &offTotals);
            QCOMPARE(offTotals.rendered, 5 * (level + 1));
            QCOMPARE(offTotals.chosen, offTotals.rendered);
            QCOMPARE(offTotals.complementary, 0);
            for (int a = 0; a < 10; a += 2) {
                for (int j = 0; j <= level; ++j) {
                    const auto &wave = held.waves[static_cast<std::size_t>(a * level + j)];
                    const ImpulseRendering rendering =
                        impulseRendering(wave, true, chosenIndex, false);
                    QVERIFY(rendering.rendered);
                    QCOMPARE(rendering.color, chosen);
                }
            }
            for (int a = 1; a < 10; a += 2) {
                for (int j = 1; j < level; ++j) {
                    const auto &wave = held.waves[static_cast<std::size_t>(a * level + j)];
                    QVERIFY(!impulseRendering(wave, true, chosenIndex, false).rendered);
                }
            }
            RenderedTotals onTotals;
            checkRenderedImpulses(held, true, chosenIndex, true, &onTotals);
            QCOMPARE(onTotals.rendered, 10 * level);
            QCOMPARE(onTotals.chosen, 5 * level);
            QCOMPARE(onTotals.complementary, 5 * level);

            for (double avVariant : {0.0, 0.5, 1.0, 2.0}) {
                const auto heldVariant = simulationGeometry(finalFrame, avVariant, level);
                QCOMPARE(int(heldVariant.waves.size()), 10 * level);
                RenderedTotals variantTotals;
                checkRenderedImpulses(heldVariant, true, chosenIndex, false, &variantTotals);
                QCOMPARE(variantTotals.rendered, 5 * (level + 1));
                for (const auto &wave : heldVariant.waves) {
                    QVERIFY(near(wave.centerX, avVariant * wave.emissionTime));
                    QVERIFY(near(wave.radius, 10.0 - wave.emissionTime));
                }
            }

            // Already rendered visible waves keep expanding across phase boundaries;
            // the shared boundary at e = 1 appears once after t = 1 and stays chosen.
            const double growthAv = 0.5;
            const qint64 beforeFrame = 54; // t = 0.9
            const double outerBefore = simulationGeometry(beforeFrame, growthAv, level).waves.front().radius;
            for (qint64 frame : {60, 66, 90}) {
                const auto geometry = simulationGeometry(frame, growthAv, level);
                QVERIFY(!geometry.waves.empty());
                const auto &outer = geometry.waves.front();
                QCOMPARE(outer.emission, qint64(0));
                QVERIFY(near(outer.centerX, 0.0));
                QVERIFY(near(outer.radius, frame / double(framesPerSecond)));
                QVERIFY(outer.radius > outerBefore);
                const ImpulseRendering rendering =
                    impulseRendering(outer, true, chosenIndex, false);
                QVERIFY(rendering.rendered);
                QCOMPARE(rendering.color, chosen);
            }
            const auto boundaryBefore = simulationGeometry(60, growthAv, level);
            QCOMPARE(int(boundaryBefore.waves.size()), level);
            for (qint64 frame : {61, 90}) {
                const auto geometry = simulationGeometry(frame, growthAv, level);
                const qint64 boundaryIndex = level;
                QVERIFY(boundaryIndex < qint64(geometry.waves.size()));
                const auto &boundary = geometry.waves[static_cast<std::size_t>(boundaryIndex)];
                QCOMPARE(boundary.emission, boundaryIndex);
                QVERIFY(near(boundary.emissionTime, 1.0));
                QVERIFY(near(boundary.centerX, growthAv));
                QVERIFY(near(boundary.radius, frame / double(framesPerSecond) - 1.0));
                const ImpulseRendering rendering =
                    impulseRendering(boundary, true, chosenIndex, false);
                QVERIFY(rendering.rendered);
                QCOMPARE(rendering.color, chosen);
            }
        }

        // Visible gap: a complementary interior sphere is omitted with complementary
        // display disabled, while continuous emission renders it in the same place.
        {
            FixtureView gapView;
            gapView.resize(700, 400);
            gapView.show();
            QVERIFY(QTest::qWaitForWindowExposed(&gapView));
            const double gapDpr = gapView.devicePixelRatioF();
            const QColor background = gapView.frame()->background;
            gapView.setChosenColorIndex(chosenIndex);
            gapView.setResolution(2);
            gapView.setAv(2.0);
            gapView.setSimulationFrame(96); // t = 1.6, complementary interior emitted at e = 1.5
            gapView.setPhase(RunPhase::Running);
            gapView.setComplementaryDisplayEnabled(false);
            gapView.setAlternatingEnabled(true);
            const auto gapped = gapView.grab().toImage();
            const QPointF omittedInterior =
                projectLogical(gapView, QVector3D(3.0f, 0.0f, 0.0f));
            QCOMPARE(colorAtLogical(gapped, omittedInterior, gapDpr), background);
            gapView.setAlternatingEnabled(false);
            const auto continuousGap = gapView.grab().toImage();
            QVERIFY(colorDistance(colorAtLogical(continuousGap, omittedInterior, gapDpr),
                                  background) > 5);
        }

        // Visible waves keep expanding at the normal rate from a visible phase boundary
        // into the complementary phase (real rendered surface check).
        {
            FixtureView expansionView;
            expansionView.resize(360, 300);
            expansionView.show();
            QVERIFY(QTest::qWaitForWindowExposed(&expansionView));
            const double expansionDpr = expansionView.devicePixelRatioF();
            const QColor expansionBackground = expansionView.frame()->background;
            expansionView.setChosenColorIndex(chosenIndex);
            expansionView.setResolution(2);
            expansionView.setAlternatingEnabled(true);
            expansionView.setComplementaryDisplayEnabled(false);
            expansionView.setPhase(RunPhase::Running);
            expansionView.setAv(0.0);
            const QPointF expansionSample =
                projectLogical(expansionView, QVector3D(0.0f, 0.98f, 0.0f));
            expansionView.setSimulationFrame(54); // t = 0.9, outer radius 0.9
            QCOMPARE(colorAtLogical(expansionView.grab().toImage(), expansionSample, expansionDpr),
                     expansionBackground);
            expansionView.setSimulationFrame(66); // t = 1.1, outer radius 1.1 in complementary phase
            QCOMPARE(expansionView.jelenpontColor(), complementary);
            const QColor expandedPixel =
                colorAtLogical(expansionView.grab().toImage(), expansionSample, expansionDpr);
            QVERIFY(shellColorMatches(expandedPixel, expansionBackground, chosen));
        }

        // Jelenpont stays visible, moving at AV x t, clickable and hit-testable in both
        // phases; invalid AV is ignored as before.
        {
            FixtureView motion;
            motion.resize(700, 400);
            motion.show();
            QVERIFY(QTest::qWaitForWindowExposed(&motion));
            motion.setChosenColorIndex(chosenIndex);
            motion.setResolution(2);
            motion.setAlternatingEnabled(true);
            motion.setComplementaryDisplayEnabled(false);
            motion.setPhase(RunPhase::Running);
            auto *sourcePopup = motion.findChild<QWidget *>("source-popup");
            QVERIFY(sourcePopup);
            const QColor motionBackground = motion.frame()->background;
            for (double av : {0.0, 0.5, 1.0, 2.0}) {
                motion.setAv(av);
                for (qint64 frame : {0, 30, 90}) {
                    motion.setSimulationFrame(frame);
                    const double time = frame / double(framesPerSecond);
                    const auto scene = motion.frame();
                    QVERIFY(scene);
                    QVERIFY(near(scene->pointPositionWorld.x(), float(av * time), 1e-4f));
                    QCOMPARE(scene->pointPositionWorld.y(), 0.0f);
                    QCOMPARE(scene->pointPositionWorld.z(), 0.0f);
                    const bool complementaryPhase = ((frame / framesPerSecond) % 2) == 1;
                    const QColor expected = complementaryPhase ? complementary : chosen;
                    QCOMPARE(motion.jelenpontColor(), expected);
                    QVERIFY(motion.previewCircles().isEmpty());
                    const QPointF source = projectLogical(motion, scene->pointPositionWorld);
                    const QImage image = motion.grab().toImage();
                    const double dpr = motion.devicePixelRatioF();
                    if (av == 0.0)
                        QCOMPARE(image.pixelColor(qRound(image.width() / 2.0),
                                                  qRound(image.height() / 2.0)),
                                 expected);
                    const QPoint sourcePixel(qRound(source.x() * dpr), qRound(source.y() * dpr));
                    QColor nearest = motionBackground;
                    int nearestDistance = std::numeric_limits<int>::max();
                    for (int oy = -2; oy <= 2; ++oy) {
                        for (int ox = -2; ox <= 2; ++ox) {
                            const QPoint point = sourcePixel + QPoint(ox, oy);
                            if (!image.rect().contains(point))
                                continue;
                            const QColor color = image.pixelColor(point);
                            const int distance = colorDistance(color, expected);
                            if (distance < nearestDistance) {
                                nearestDistance = distance;
                                nearest = color;
                            }
                        }
                    }
                    QVERIFY2(colorDistance(nearest, expected) <= 40,
                             qPrintable(QStringLiteral("av %1 frame %2 point pixel (%3,%4,%5)")
                                            .arg(av)
                                            .arg(frame)
                                            .arg(nearest.red())
                                            .arg(nearest.green())
                                            .arg(nearest.blue())));
                    QTest::mouseMove(&motion, source.toPoint());
                    QCOMPARE(motion.cursor().shape(), Qt::PointingHandCursor);
                    motion.closeSourcePopup();
                    QVERIFY(!sourcePopup->isVisible());
                    QTest::mouseClick(&motion, Qt::LeftButton, {}, source.toPoint());
                    QVERIFY(sourcePopup->isVisible());
                    QCOMPARE(motion.jelenpontColor(), expected);
                    motion.closeSourcePopup();
                    QVERIFY(!sourcePopup->isVisible());
                }
            }
            motion.setAv(0.5);
            for (qint64 frame : {0, 30, 90}) {
                motion.setSimulationFrame(frame);
                const auto before = motion.frame()->pointPositionWorld;
                motion.setAv(-1.0);
                motion.setAv(std::numeric_limits<double>::quiet_NaN());
                motion.setAv(std::numeric_limits<double>::infinity());
                QCOMPARE(motion.av(), 0.5);
                QCOMPARE(motion.frame()->pointPositionWorld, before);
            }
        }

        // Alternating disabled: all 10N shells render chosen with no gaps or
        // complementary color, regardless of the complementary-display setting.
        FixtureView continuousView;
        continuousView.resize(500, 400);
        continuousView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&continuousView));
        const double continuousDpr = continuousView.devicePixelRatioF();
        continuousView.resize(qCeil(3400.0 / continuousDpr), 300);
        QCoreApplication::processEvents();
        const QColor continuousBackground = continuousView.frame()->background;
        continuousView.setChosenColorIndex(chosenIndex);
        continuousView.setAlternatingEnabled(false);
        continuousView.setPhase(RunPhase::Running);
        continuousView.setAv(2.5);
        for (int level : levels) {
            continuousView.setResolution(level);
            for (qint64 frame : {90, 600}) {
                continuousView.setSimulationFrame(frame);
                const auto geometry = simulationGeometry(frame, continuousView.av(), level);
                QVERIFY(!geometry.waves.empty());
                const auto &newest = geometry.waves.back();
                const QPointF sample = projectLogical(
                    continuousView, QVector3D(static_cast<float>(newest.centerX), 0.0f, 0.0f));
                continuousView.setComplementaryDisplayEnabled(false);
                const QImage withoutComplementary = continuousView.grab().toImage();
                continuousView.setComplementaryDisplayEnabled(true);
                const QImage withComplementary = continuousView.grab().toImage();
                QCOMPARE(withComplementary, withoutComplementary);
                for (bool display : {false, true}) {
                    const QImage &image = display ? withComplementary : withoutComplementary;
                    const QColor samplePixel = colorAtLogical(image, sample, continuousDpr);
                    QVERIFY2(colorDistance(samplePixel, continuousBackground) > 5,
                             qPrintable(QStringLiteral("level %1 frame %2 shell pixel (%3,%4,%5)")
                                            .arg(level)
                                            .arg(frame)
                                            .arg(samplePixel.red())
                                            .arg(samplePixel.green())
                                            .arg(samplePixel.blue())));
                    QVERIFY2(shellColorMatches(samplePixel, continuousBackground, chosen),
                             qPrintable(QStringLiteral("level %1 frame %2 chosen shell pixel (%3,%4,%5)")
                                            .arg(level)
                                            .arg(frame)
                                            .arg(samplePixel.red())
                                            .arg(samplePixel.green())
                                            .arg(samplePixel.blue())));
                    RenderedTotals totals;
                    checkRenderedImpulses(geometry, false, chosenIndex, display, &totals);
                    QCOMPARE(totals.rendered, int(geometry.waves.size()));
                    QCOMPARE(totals.chosen, totals.rendered);
                    QCOMPARE(totals.complementary, 0);
                }
                if (frame == finalFrame) {
                    RenderedTotals totals;
                    checkRenderedImpulses(geometry, false, chosenIndex, true, &totals);
                    QCOMPARE(totals.rendered, 10 * level);
                    QCOMPARE(totals.chosen, 10 * level);
                    QCOMPARE(totals.complementary, 0);
                }
            }
        }

        // Stopped t = 0 source preview stays the chosen-color continuous circle set
        // and rendered scene under alternating existence with complementary display on/off.
        {
            FixtureView previewView;
            previewView.resize(500, 400);
            previewView.show();
            QVERIFY(QTest::qWaitForWindowExposed(&previewView));
            const double previewDpr = previewView.devicePixelRatioF();
            const QColor previewBackground = previewView.frame()->background;
            previewView.setChosenColorIndex(chosenIndex);
            previewView.setResolution(2);
            previewView.setAv(0.5);
            previewView.setSimulationFrame(0);
            previewView.setPhase(RunPhase::Stopped);
            previewView.setAlternatingEnabled(false);
            previewView.setComplementaryDisplayEnabled(false);
            const QList<PreviewCircle> referenceCircles = previewView.previewCircles();
            QCOMPARE(referenceCircles.size(), 4);
            const QImage referencePreview = previewView.grab().toImage();
            const QPointF previewPoint = previewTopPoint(previewView, 0.5);
            for (int level : levels) {
                previewView.setResolution(level);
                for (bool alternating : {true, false}) {
                    for (bool display : {false, true}) {
                        if (!alternating && !display)
                            continue; // the alternating-disabled reference is already captured
                        previewView.setAlternatingEnabled(alternating);
                        previewView.setComplementaryDisplayEnabled(display);
                        const auto circles = previewView.previewCircles();
                        QCOMPARE(circles.size(), referenceCircles.size());
                        for (int i = 0; i < circles.size(); ++i) {
                            QVERIFY(near(circles[i].center.x(), referenceCircles[i].center.x()));
                            QVERIFY(near(circles[i].center.y(), referenceCircles[i].center.y()));
                            QVERIFY(near(circles[i].radius, referenceCircles[i].radius));
                        }
                        const QImage image = previewView.grab().toImage();
                        QCOMPARE(image, referencePreview);
                        const QColor peak = strongestPixelNear(image, previewPoint, previewDpr,
                                                               previewBackground);
                        QVERIFY(colorDistance(peak, previewBackground) > 5);
                        QVERIFY2(shellColorMatches(peak, previewBackground, chosen, 3.0, 0.7),
                                 qPrintable(QStringLiteral("preview pixel (%1,%2,%3)")
                                                .arg(peak.red())
                                                .arg(peak.green())
                                                .arg(peak.blue())));
                    }
                }
            }
        }

        // Schedule and phase depend only on simulation time, not AV or resolution.
        FixtureView scheduleView;
        scheduleView.resize(400, 300);
        scheduleView.setChosenColorIndex(chosenIndex);
        scheduleView.setAlternatingEnabled(true);
        for (qint64 frame : {0, 30, 60, 61, 90, 120, 180, 300, 599, 600}) {
            const qint64 bounded = std::clamp<qint64>(frame, 0, finalFrame);
            const bool complementaryPhase = ((bounded / framesPerSecond) % 2) == 1;
            const QColor expected = complementaryPhase ? complementary : chosen;
            for (double av : {0.0, 0.5, 1.0, 2.0, 7.25}) {
                scheduleView.setAv(av);
                for (int level : levels) {
                    scheduleView.setResolution(level);
                    scheduleView.setSimulationFrame(frame);
                    QCOMPARE(scheduleView.jelenpontColor(), expected);
                    QVERIFY(scheduleView.alternatingEnabled());
                }
            }
        }
        for (double av : {0.0, 0.5, 1.0, 2.0}) {
            const auto geometry = simulationGeometry(finalFrame, av, 2);
            for (int boundary = 0; boundary < 10; ++boundary) {
                const auto &wave = geometry.waves[static_cast<std::size_t>(boundary * 2)];
                QVERIFY(impulseRendering(wave, true, chosenIndex, false).rendered);
                QCOMPARE(impulseRendering(wave, true, chosenIndex, true).color,
                         boundary % 2 == 0 ? chosen : complementary);
            }
        }
    }
    void heldEndpointColorComposition()
    {
        constexpr int chosenIndex = 3; // Violet chosen, Lime paired complementary
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        QVERIFY(chosen != complementary);

        const int levels[]{1, 2, 5, 10};
        const int visibleOnlyCounts[]{10, 15, 30, 55}; // 5(N + 1) at N = 1/2/5/10
        struct ModeCase
        {
            bool alternating;
            bool complementaryDisplay;
        };
        const ModeCase modes[]{
            {false, false},
            {false, true},
            {true, true},
            {true, false},
        };

        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        const double av = 2.5;
        view.resize(qCeil(3240.0 / dpr), 240);
        QCoreApplication::processEvents();
        const QColor background = view.frame()->background;

        for (int index = 0; index < 4; ++index) {
            const int level = levels[index];
            const auto held = simulationGeometry(600, av, level);
            QVERIFY(near(held.sourceX, av * 10.0));
            QCOMPARE(int(held.waves.size()), 10 * level);
            for (const auto &wave : held.waves) {
                QVERIFY(wave.radius > 0.0);
                QVERIFY(wave.emissionTime < 10.0);
                QCOMPARE(wave.resolution, level);
            }

            for (const ModeCase &mode : modes) {
                int renderedCount = 0;
                int chosenCount = 0;
                int complementaryCount = 0;
                for (const auto &wave : held.waves) {
                    const ImpulseRendering rendering =
                        impulseRendering(wave, mode.alternating, chosenIndex, mode.complementaryDisplay);
                    const int waveLevel = wave.resolution >= 1 ? wave.resolution : 1;
                    const qint64 impulse = wave.emission / waveLevel;
                    const bool sharedBoundary = wave.emission % waveLevel == 0;

                    bool expectedRendered = false;
                    QColor expectedColor;
                    if (!mode.alternating) {
                        expectedRendered = true;
                        expectedColor = chosen;
                    } else if (mode.complementaryDisplay) {
                        expectedRendered = true;
                        expectedColor = impulse % 2 == 0 ? chosen : complementary;
                    } else {
                        expectedRendered = impulse % 2 == 0 || sharedBoundary;
                        expectedColor = chosen;
                    }
                    QCOMPARE(rendering.rendered, expectedRendered);
                    if (!expectedRendered)
                        continue;
                    ++renderedCount;
                    QCOMPARE(rendering.color, expectedColor);
                    if (rendering.color == chosen)
                        ++chosenCount;
                    else if (rendering.color == complementary)
                        ++complementaryCount;
                    else
                        QFAIL("unexpected rendered impulse color");

                    if (sharedBoundary) {
                        const qint64 boundaryTime = wave.emission / waveLevel;
                        if (mode.alternating && mode.complementaryDisplay)
                            QCOMPARE(rendering.color, boundaryTime % 2 == 0 ? chosen : complementary);
                        else
                            QCOMPARE(rendering.color, chosen);
                    }
                }

                if (!mode.alternating) {
                    QCOMPARE(renderedCount, 10 * level);
                    QCOMPARE(chosenCount, 10 * level);
                    QCOMPARE(complementaryCount, 0);
                } else if (mode.complementaryDisplay) {
                    QCOMPARE(renderedCount, 10 * level);
                    QCOMPARE(chosenCount, 5 * level);
                    QCOMPARE(complementaryCount, 5 * level);
                } else {
                    QCOMPARE(renderedCount, 5 * (level + 1));
                    QCOMPARE(renderedCount, visibleOnlyCounts[index]);
                    QCOMPARE(chosenCount, renderedCount);
                    QCOMPARE(complementaryCount, 0);
                }

                view.setChosenColorIndex(chosenIndex);
                view.setAv(av);
                view.setAlternatingEnabled(mode.alternating);
                view.setComplementaryDisplayEnabled(mode.complementaryDisplay);
                view.setResolution(level);
                view.setSimulationFrame(600);
                view.setPhase(RunPhase::Held);
                QCOMPARE(view.jelenpontColor(), chosen);
                const QImage image = view.grab().toImage();

                // Left edge of the t = 0 outer boundary is uncovered by later spheres.
                const QPointF chosenPoint = projectLogical(view, QVector3D(-9.8f, 0.0f, 0.0f));
                const QColor chosenPixel = colorAtLogical(image, chosenPoint, dpr);
                QVERIFY(shellColorMatches(chosenPixel, background, chosen));
                QVERIFY(!shellColorMatches(chosenPixel, background, complementary));

                // With AV > 2 the newest positive-radius sphere center is exposed.
                const auto &newest = held.waves.back();
                const QPointF newestPoint =
                    projectLogical(view, QVector3D(float(newest.centerX), 0.0f, 0.0f));
                const QColor newestPixel = colorAtLogical(image, newestPoint, dpr);
                const ImpulseRendering newestRendering =
                    impulseRendering(newest, mode.alternating, chosenIndex, mode.complementaryDisplay);
                if (newestRendering.rendered) {
                    QVERIFY(shellColorMatches(newestPixel, background, newestRendering.color));
                    const QColor opposite =
                        newestRendering.color == chosen ? complementary : chosen;
                    QVERIFY(!shellColorMatches(newestPixel, background, opposite));
                } else {
                    QCOMPARE(newestPixel, background);
                }
            }
        }
    }
    void paletteShellAndChrome()
    {
        FixtureView view;
        view.resize(320, 240);
        view.setPhase(RunPhase::Running);
        view.setSimulationFrame(40);
        const QColor background = view.frame()->background;
        for (int i = 0; i < 10; ++i) {
            view.setChosenColorIndex(i);
            const QImage image = view.grab().toImage();
            const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
            const QColor sample = image.pixelColor(center + QPoint(14, -22));
            const QColor expected = compositeOver(background, view.chosenColor(), 0.2);
            QVERIFY(std::abs(sample.red() - expected.red()) <= 2);
            QVERIFY(std::abs(sample.green() - expected.green()) <= 2);
            QVERIFY(std::abs(sample.blue() - expected.blue()) <= 2);
            int previous = colorDistance(sample, background);
            for (const QPoint offset : {QPoint(-4, 6), QPoint(-10, 15), QPoint(-15, 22), QPoint(-21, 31)}) {
                const int current = colorDistance(image.pixelColor(center + offset), background);
                QVERIFY(current < previous);
                previous = current;
            }
        }

        FixtureView controlsView;
        controlsView.resize(640, 480);
        auto clockOwner = EmissionClock::open(controlsView, clockConfig(FrameHandling::Drop));
        QVERIFY(clockOwner);
        EmissionClock &clock = *clockOwner;
        RunControls controls(controlsView, clock);
        controlsView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&controlsView));
        const QImage controlsBefore = controls.grab().toImage();
        for (int i = 0; i < 10; ++i) {
            controlsView.setChosenColorIndex(i);
            QCOMPARE(controls.grab().toImage(), controlsBefore);
            const QImage image = controlsView.grab().toImage();
            QCOMPARE(image.pixelColor(0, 0), QColor(3, 5, 12));
            QCOMPARE(controlsView.frame()->background, QColor(3, 5, 12));
            QCOMPARE(controlsView.frame()->lightPositionWorld, QVector3D(4.0f, 6.0f, 8.0f));
            QVERIFY(!controlsView.frame()->shadowsEnabled);
        }

        FixtureView popupView;
        popupView.resize(500, 400);
        popupView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&popupView));
        QTest::mouseClick(&popupView, Qt::LeftButton, {}, {250, 200});
        auto *popup = popupView.findChild<QWidget *>("source-popup");
        auto *close = popupView.findChild<QToolButton *>("source-close");
        auto *slider = popupView.findChild<QSlider *>("av-slider");
        QVERIFY(popup && close && slider && popup->isVisible());
        const QImage closeBefore = close->grab().toImage();
        const QImage sliderBefore = slider->grab().toImage();
        const auto panelBackground = [&](QWidget *widget) {
            const QImage image = widget->grab().toImage();
            const double scale = image.devicePixelRatio();
            return image.pixelColor(qRound(20 * scale), qRound(176 * scale));
        };
        QCOMPARE(panelBackground(popup), QColor(0x17, 0x1D, 0x2D));
        for (int i : {5, 2, 9, 0}) {
            QTest::mouseClick(colorSwatch(popup, i), Qt::LeftButton);
            QCOMPARE(popupView.chosenColorIndex(), i);
            QCOMPARE(panelBackground(popup), QColor(0x17, 0x1D, 0x2D));
            QCOMPARE(close->grab().toImage(), closeBefore);
            QCOMPARE(slider->grab().toImage(), sliderBefore);
            QCOMPARE(popupView.frame()->background, QColor(3, 5, 12));
            QCOMPARE(popupView.frame()->lightPositionWorld, QVector3D(4.0f, 6.0f, 8.0f));
        }
    }
    void resolutionChangeColorComposition()
    {
        const int resolutionSequence[]{2, 5, 10, 1};
        const double av = 2.5;
        struct StateCase
        {
            RunPhase phase;
            qint64 frame;
        };
        const StateCase states[]{
            {RunPhase::Stopped, 0},
            {RunPhase::Running, 30},   // running visible phase, t = 0.5
            {RunPhase::Running, 105},  // running complementary phase, t = 1.75
            {RunPhase::Paused, 59},    // paused visible phase, t ~ 0.983
            {RunPhase::Paused, 105},   // paused complementary phase, t = 1.75
            {RunPhase::Held, 600},     // held t = 10 endpoint
        };

        // Geometry, view and preview invariants across resolution changes.
        {
            FixtureView geometryView;
            geometryView.resize(500, 400);
            constexpr int chosenIndex = 4; // Rose chosen, Mint paired complementary
            const QColor chosen = Colors::chosenColor(chosenIndex);
            const QColor complementary = Colors::complementaryColor(chosenIndex);
            geometryView.setChosenColorIndex(chosenIndex);
            geometryView.setAv(av);
            geometryView.setAlternatingEnabled(true);
            for (const StateCase &state : states) {
                geometryView.setPhase(RunPhase::Stopped);
                geometryView.setSimulationFrame(0);
                geometryView.setSimulationFrame(state.frame);
                geometryView.setPhase(state.phase);
                geometryView.setResolution(1);
                const auto initialState = *geometryView.frame();
                const auto initialPreview = geometryView.previewCircles();
                const qint64 boundedFrame = std::clamp<qint64>(state.frame, 0, finalFrame);
                const bool complementaryPhase = ((boundedFrame / framesPerSecond) % 2) == 1;
                const QColor expectedPhaseColor = complementaryPhase ? complementary : chosen;
                QCOMPARE(geometryView.jelenpontColor(), expectedPhaseColor);
                const double time = state.frame / double(framesPerSecond);

                for (int level : resolutionSequence) {
                    geometryView.setResolution(level);
                    QCOMPARE(geometryView.resolution(), level);
                    QCOMPARE(geometryView.phase(), state.phase);
                    QCOMPARE(geometryView.chosenColorIndex(), chosenIndex);
                    QCOMPARE(geometryView.chosenColor(), chosen);
                    QCOMPARE(geometryView.complementaryColor(), complementary);
                    QCOMPARE(geometryView.simulationFrame(), state.frame);
                    QCOMPARE(geometryView.av(), av);
                    QCOMPARE(geometryView.jelenpontColor(), expectedPhaseColor);
                    const auto currentState = *geometryView.frame();
                    QCOMPARE(currentState.worldToView, initialState.worldToView);
                    QCOMPARE(currentState.projection, initialState.projection);
                    QCOMPARE(currentState.pointPositionWorld, initialState.pointPositionWorld);
                    QCOMPARE(currentState.lightPositionWorld, initialState.lightPositionWorld);
                    QCOMPARE(currentState.background, initialState.background);
                    const auto currentPreview = geometryView.previewCircles();
                    QCOMPARE(currentPreview.size(), initialPreview.size());
                    for (int i = 0; i < currentPreview.size(); ++i) {
                        QVERIFY(near(currentPreview[i].center.x(), initialPreview[i].center.x()));
                        QVERIFY(near(currentPreview[i].center.y(), initialPreview[i].center.y()));
                        QVERIFY(near(currentPreview[i].radius, initialPreview[i].radius));
                    }

                    const auto geometry = simulationGeometry(state.frame, av, level);
                    const auto baseline = simulationGeometry(state.frame, av, 1);
                    if (state.frame == 0) {
                        QVERIFY(geometry.waves.empty());
                    } else {
                        QVERIFY(!geometry.waves.empty());
                        for (const auto &wave : geometry.waves) {
                            QCOMPARE(wave.resolution, level);
                            QVERIFY(wave.radius > 0.0);
                            const double expectedEmission = double(wave.emission) / level;
                            QVERIFY(near(wave.emissionTime, expectedEmission));
                            QVERIFY(near(wave.centerX, av * expectedEmission));
                            QVERIFY(near(wave.radius, time - expectedEmission));
                            QVERIFY(wave.emissionTime < time);
                            QVERIFY(wave.emission < qint64(10 * level));
                        }
                        for (const auto &baseWave : baseline.waves) {
                            const qint64 boundaryTime = baseWave.emission;
                            const qint64 expectedIndex = boundaryTime * level;
                            QVERIFY(expectedIndex < qint64(geometry.waves.size()));
                            const auto &boundary =
                                geometry.waves[static_cast<std::size_t>(expectedIndex)];
                            QCOMPARE(boundary.emission, expectedIndex);
                            QCOMPARE(boundary.emissionTime, double(boundaryTime));
                            QVERIFY(near(boundary.centerX, baseWave.centerX));
                            QVERIFY(near(boundary.radius, baseWave.radius));
                        }
                        if (state.frame == finalFrame) {
                            QCOMPARE(int(geometry.waves.size()), 10 * level);
                            QVERIFY(geometry.waves.back().emission < qint64(10 * level));
                        }
                    }
                }
            }
        }

        // Full pure-seam matrix: every palette entry (both reciprocal directions),
        // both flag modes, every state and resolution transition.
        {
            FixtureView stateView;
            stateView.resize(240, 160);
            stateView.setAv(av);
            for (int chosenIndex = 0; chosenIndex < Colors::paletteSize; ++chosenIndex) {
                const QColor chosen = Colors::chosenColor(chosenIndex);
                const QColor complementary = Colors::complementaryColor(chosenIndex);
                QVERIFY(chosen != complementary);
                stateView.setChosenColorIndex(chosenIndex);
                for (const StateCase &state : states) {
                    stateView.setPhase(RunPhase::Stopped);
                    stateView.setSimulationFrame(0);
                    stateView.setSimulationFrame(state.frame);
                    stateView.setPhase(state.phase);
                    const qint64 boundedFrame = std::clamp<qint64>(state.frame, 0, finalFrame);
                    const bool complementaryPhase =
                        ((boundedFrame / framesPerSecond) % 2) == 1;
                    const bool expectPreview =
                        state.phase == RunPhase::Stopped && state.frame == 0;
                    for (bool alternating : {false, true}) {
                        stateView.setAlternatingEnabled(alternating);
                        for (bool complementaryDisplay : {false, true}) {
                            stateView.setComplementaryDisplayEnabled(complementaryDisplay);
                            const QColor expectedPoint =
                                alternating && complementaryPhase ? complementary : chosen;
                            for (int level : resolutionSequence) {
                                stateView.setResolution(level);
                                QCOMPARE(stateView.resolution(), level);
                                QCOMPARE(stateView.phase(), state.phase);
                                QCOMPARE(stateView.simulationFrame(), state.frame);
                                QCOMPARE(stateView.av(), av);
                                QCOMPARE(stateView.chosenColorIndex(), chosenIndex);
                                QCOMPARE(stateView.complementaryColorIndex(),
                                         Colors::complementaryIndex(chosenIndex));
                                QCOMPARE(stateView.chosenColor(), chosen);
                                QCOMPARE(stateView.complementaryColor(), complementary);
                                QCOMPARE(stateView.jelenpontColor(), expectedPoint);
                                QCOMPARE(stateView.previewCircles().isEmpty(), !expectPreview);

                                const auto geometry = simulationGeometry(state.frame, av, level);
                                RenderedTotals totals;
                                checkRenderedImpulses(geometry, alternating, chosenIndex,
                                                      complementaryDisplay, &totals);
                                const int waveCount = int(geometry.waves.size());
                                QCOMPARE(totals.chosen + totals.complementary, totals.rendered);
                                if (!alternating) {
                                    QCOMPARE(totals.rendered, waveCount);
                                    QCOMPARE(totals.chosen, totals.rendered);
                                    QCOMPARE(totals.complementary, 0);
                                } else if (complementaryDisplay) {
                                    QCOMPARE(totals.rendered, waveCount);
                                    if (state.frame == finalFrame) {
                                        QCOMPARE(totals.chosen, 5 * level);
                                        QCOMPARE(totals.complementary, 5 * level);
                                    }
                                } else {
                                    QCOMPARE(totals.complementary, 0);
                                    QCOMPARE(totals.chosen, totals.rendered);
                                    if (state.frame == finalFrame)
                                        QCOMPARE(totals.rendered, 5 * (level + 1));
                                    else if (state.frame > 0)
                                        QVERIFY(totals.rendered > 0);
                                    else
                                        QCOMPARE(totals.rendered, 0);
                                }
                            }
                        }
                    }
                }
            }
        }

        // Rendered palette sweep at held t = 10: all 10 palette entries show actual
        // chosen outer-boundary and paired complementary newest spheres across
        // representative resolution changes.
        const int renderedLevels[]{2, 5, 10, 1};
        const double renderedAv = 3.0;
        {
            FixtureView view;
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const double dpr = view.devicePixelRatioF();
            const double maxCenterPhysical =
                renderedAv * (10.0 - 1.0 / 10.0) * 60.0;
            const int physicalWidth = qCeil(2.0 * (maxCenterPhysical + 60.0));
            const int physicalHeight = 120;
            view.resize(qCeil(physicalWidth / dpr), qCeil(physicalHeight / dpr));
            QCoreApplication::processEvents();
            const QColor background = view.frame()->background;
            view.setAv(renderedAv);
            view.setAlternatingEnabled(true);
            view.setComplementaryDisplayEnabled(true);
            view.setSimulationFrame(600);
            view.setPhase(RunPhase::Held);

            for (int chosenIndex = 0; chosenIndex < Colors::paletteSize; ++chosenIndex) {
                const QColor chosen = Colors::chosenColor(chosenIndex);
                const QColor complementary = Colors::complementaryColor(chosenIndex);
                view.setChosenColorIndex(chosenIndex);
                for (int level : renderedLevels) {
                    view.setResolution(level);
                    QCOMPARE(view.phase(), RunPhase::Held);
                    QCOMPARE(view.jelenpontColor(), chosen);
                    const auto geometry = simulationGeometry(600, renderedAv, level);
                    QCOMPARE(int(geometry.waves.size()), 10 * level);

                    const QPointF chosenPoint =
                        projectLogical(view, QVector3D(-9.8f, 0.0f, 0.0f));
                    const QColor chosenPixel = grabbedColorAt(view, chosenPoint);
                    QVERIFY2(shellColorMatches(chosenPixel, background, chosen),
                             qPrintable(QStringLiteral("entry %1 level %2 chosen held pixel (%3,%4,%5)")
                                            .arg(chosenIndex)
                                            .arg(level)
                                            .arg(chosenPixel.red())
                                            .arg(chosenPixel.green())
                                            .arg(chosenPixel.blue())));
                    QVERIFY(!shellColorMatches(chosenPixel, background, complementary));

                    const auto &newest = geometry.waves.back();
                    QCOMPARE(newest.emission, qint64(10 * level - 1));
                    const QPointF newestPoint =
                        projectLogical(view, QVector3D(float(newest.centerX), 0.0f, 0.0f));
                    const QColor newestPixel = grabbedColorAt(view, newestPoint);
                    QVERIFY2(shellColorMatches(newestPixel, background, complementary),
                             qPrintable(QStringLiteral("entry %1 level %2 paired held pixel (%3,%4,%5)")
                                            .arg(chosenIndex)
                                            .arg(level)
                                            .arg(newestPixel.red())
                                            .arg(newestPixel.green())
                                            .arg(newestPixel.blue())));
                    QVERIFY(!shellColorMatches(newestPixel, background, chosen));
                }
            }
        }

        // Representative reciprocal pair across the remaining states and both
        // flag combinations through resolution changes, with isolated shell-pixel
        // checks for chosen and paired/omitted responses.
        {
            struct RenderedState
            {
                RunPhase phase;
                qint64 frame;
            };
            const RenderedState renderedStates[]{
                {RunPhase::Running, 30},
                {RunPhase::Running, 105},
                {RunPhase::Paused, 59},
                {RunPhase::Paused, 105},
                {RunPhase::Held, 600},
            };
            const int reciprocalPair[]{4, 9}; // Rose <-> Mint in both directions

            FixtureView view;
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const double dpr = view.devicePixelRatioF();
            const double maxCenterPhysical =
                renderedAv * (10.0 - 1.0 / 10.0) * 60.0;
            const int physicalWidth = qCeil(2.0 * (maxCenterPhysical + 60.0));
            const int physicalHeight = 120;
            view.resize(qCeil(physicalWidth / dpr), qCeil(physicalHeight / dpr));
            QCoreApplication::processEvents();
            view.setAv(renderedAv);
            const QColor background = view.frame()->background;

            for (int chosenIndex : reciprocalPair) {
                const QColor chosen = Colors::chosenColor(chosenIndex);
                const QColor complementary = Colors::complementaryColor(chosenIndex);
                for (const RenderedState &state : renderedStates) {
                    const double time = state.frame / double(framesPerSecond);
                    const qint64 boundedFrame =
                        std::clamp<qint64>(state.frame, 0, finalFrame);
                    const bool complementaryPhase =
                        ((boundedFrame / framesPerSecond) % 2) == 1;
                    for (bool alternating : {false, true}) {
                        for (bool complementaryDisplay : {false, true}) {
                            view.setPhase(RunPhase::Stopped);
                            view.setSimulationFrame(0);
                            view.setChosenColorIndex(chosenIndex);
                            view.setAlternatingEnabled(alternating);
                            view.setComplementaryDisplayEnabled(complementaryDisplay);
                            view.setSimulationFrame(state.frame);
                            view.setPhase(state.phase);
                            const QColor expectedPoint =
                                alternating && complementaryPhase ? complementary : chosen;
                            for (int level : resolutionSequence) {
                                view.setResolution(level);
                                QCOMPARE(view.resolution(), level);
                                QCOMPARE(view.phase(), state.phase);
                                QCOMPARE(view.simulationFrame(), state.frame);
                                QCOMPARE(view.av(), renderedAv);
                                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                                QCOMPARE(view.chosenColor(), chosen);
                                QCOMPARE(view.complementaryColor(), complementary);
                                QCOMPARE(view.alternatingEnabled(), alternating);
                                QCOMPARE(view.complementaryDisplayEnabled(),
                                         complementaryDisplay);
                                QCOMPARE(view.jelenpontColor(), expectedPoint);

                                const QPointF outerPoint = projectLogical(
                                    view, QVector3D(float(-time + 0.15), 0.0f, 0.0f));
                                const QColor outerPixel = grabbedColorAt(view, outerPoint);
                                QVERIFY2(shellColorMatches(outerPixel, background, chosen),
                                         qPrintable(QStringLiteral("pair %1 state %2 mode %3/%4 level %5 chosen pixel (%6,%7,%8)")
                                                        .arg(chosenIndex)
                                                        .arg(int(state.phase))
                                                        .arg(alternating)
                                                        .arg(complementaryDisplay)
                                                        .arg(level)
                                                        .arg(outerPixel.red())
                                                        .arg(outerPixel.green())
                                                        .arg(outerPixel.blue())));
                                QVERIFY(!shellColorMatches(outerPixel, background, complementary));

                                const auto geometry =
                                    simulationGeometry(state.frame, renderedAv, level);
                                QVERIFY(!geometry.waves.empty());
                                const auto &newest = geometry.waves.back();
                                const QPointF newestPoint = projectLogical(
                                    view, QVector3D(float(newest.centerX), 0.0f, 0.0f));
                                const QColor newestPixel = grabbedColorAt(view, newestPoint);
                                const ImpulseRendering rendering =
                                    impulseRendering(newest, alternating, chosenIndex,
                                                     complementaryDisplay);
                                if (rendering.rendered) {
                                    QVERIFY2(shellColorMatches(newestPixel, background,
                                                               rendering.color),
                                             qPrintable(QStringLiteral("pair %1 state %2 mode %3/%4 level %5 newest pixel (%6,%7,%8)")
                                                            .arg(chosenIndex)
                                                            .arg(int(state.phase))
                                                            .arg(alternating)
                                                            .arg(complementaryDisplay)
                                                            .arg(level)
                                                            .arg(newestPixel.red())
                                                            .arg(newestPixel.green())
                                                            .arg(newestPixel.blue())));
                                    const QColor opposite =
                                        rendering.color == chosen ? complementary : chosen;
                                    QVERIFY(!shellColorMatches(newestPixel, background, opposite));
                                } else {
                                    QCOMPARE(newestPixel, background);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    void projectedMotion()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        const qint64 frame = 90;
        const double time = 1.5;
        view.setSimulationFrame(frame);

        const auto checkProjection = [&](double zoomFactor, bool identity) {
            const QPointF origin = projectLogical(view, QVector3D());
            QVERIFY(near(origin.x(), view.width() / 2.0, 1e-3));
            QVERIFY(near(origin.y(), view.height() / 2.0, 1e-3));
            const QPointF xUnit = projectLogical(view, QVector3D(1, 0, 0)) - origin;
            const QPointF yUnit = projectLogical(view, QVector3D(0, 1, 0)) - origin;
            if (identity) {
                QVERIFY(near(xUnit.x(), 60.0 * zoomFactor / dpr, 1e-3));
                QVERIFY(near(xUnit.y(), 0.0, 1e-3));
                QVERIFY(near(yUnit.x(), 0.0, 1e-3));
                QVERIFY(near(yUnit.y(), -60.0 * zoomFactor / dpr, 1e-3));
            }

            for (double av : {0.0, 0.5, 1.0, 2.0}) {
                view.setAv(av);
                const auto scene = view.frame();
                QVERIFY(scene);
                QVERIFY(std::abs(scene->pointPositionWorld.x() - float(av * time)) < 1e-4f);
                const QPointF source = projectLogical(view, QVector3D(float(av * time), 0, 0));
                const QPointF forward = projectLogical(view, QVector3D(float(time), 0, 0));
                if (av == 0.0) {
                    QVERIFY(near(source.x(), origin.x(), 1e-3));
                    QVERIFY(near(source.y(), origin.y(), 1e-3));
                }
                if (av == 1.0) {
                    QVERIFY(near(source.x(), forward.x(), 1e-3));
                    QVERIFY(near(source.y(), forward.y(), 1e-3));
                }
                const QPointF displacement = source - origin;
                const QPointF forwardDisplacement = forward - origin;
                QVERIFY(near(displacement.x(), av * forwardDisplacement.x(), 1e-3));
                QVERIFY(near(displacement.y(), av * forwardDisplacement.y(), 1e-3));
                QVERIFY(near(displacement.x(), av * time * xUnit.x(), 1e-3));
                QVERIFY(near(displacement.y(), av * time * xUnit.y(), 1e-3));

                const QPointF center1 = projectLogical(view, QVector3D(float(av), 0, 0)) - origin;
                QVERIFY(near(center1.x(), av * xUnit.x(), 1e-3));
                QVERIFY(near(center1.y(), av * xUnit.y(), 1e-3));
                if (identity) {
                    const double radiusLogical = time * 60.0 * zoomFactor / dpr;
                    QVERIFY(near(forwardDisplacement.x(), radiusLogical, 1e-3));
                    QVERIFY(near(displacement.x(), av * radiusLogical, 1e-3));
                }
            }
        };

        checkProjection(1.0, true);
        scroll(view, {0, 960});
        checkProjection(2.0, true);
        scroll(view, {0, -1920});
        checkProjection(0.5, true);
        scroll(view, {0, 960});

        const QPointF beforeOrbit = projectLogical(view, QVector3D(1, 0, 0)) - projectLogical(view, QVector3D());
        QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
        QTest::mouseMove(&view, {90, 45});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 45});
        const QPointF afterOrbit = projectLogical(view, QVector3D(1, 0, 0)) - projectLogical(view, QVector3D());
        QVERIFY(!near(afterOrbit.x(), beforeOrbit.x(), 1e-3) || !near(afterOrbit.y(), beforeOrbit.y(), 1e-3));
        checkProjection(1.0, false);

        view.setAv(0.5);
        const QImage image = view.grab().toImage();
        const QColor pixel = colorAtLogical(image, projectLogical(view, QVector3D(0.75f, 0, 0)), dpr);
        QVERIFY(pixel.green() > 200 && pixel.blue() > 200 && pixel.red() < 100);
    }
    void movingWaveForms()
    {
        FixtureView view;
        view.resize(640, 480);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        const QColor background = view.frame()->background;

        // AV 0 and 0.5 at t = 3: +x past-space density grows.
        view.setSimulationFrame(180);
        view.setAv(0.0);
        const QImage symmetric = view.grab().toImage();
        view.setAv(0.5);
        const QImage slow = view.grab().toImage();
        const QPointF plus = projectLogical(view, QVector3D(1.5f, 0, 0));
        QVERIFY(colorDistance(colorAtLogical(slow, plus, dpr), background) >
                colorDistance(colorAtLogical(symmetric, plus, dpr), background) + 8);
        QVERIFY(symmetric != slow);

        // AV 1 at t = 2: the event horizon passes through the source.
        view.setSimulationFrame(120);
        view.setAv(0.0);
        checkSurfaceEdge(view.grab().toImage(), 120);
        view.setAv(1.0);
        const QImage tangent = view.grab().toImage();
        for (QPoint direction : {QPoint(-1, 0), QPoint(0, 1), QPoint(0, -1)})
            checkEdgeDrop(tangent, direction, 120);
        const QPointF sourceOne = projectLogical(view, QVector3D(2.0f, 0, 0));
        const QColor sourcePixel = colorAtLogical(tangent, sourceOne, dpr);
        QVERIFY(sourcePixel.green() > 200 && sourcePixel.blue() > 200 && sourcePixel.red() < 100);
        const QPointF beyond = projectLogical(view, QVector3D(2.5f, 0, 0));
        QCOMPARE(colorAtLogical(tangent, beyond, dpr), background);

        // AV 2 at t = 2: the newest wave is detached behind a fast source.
        view.setAv(2.0);
        const QImage conical = view.grab().toImage();
        const QPointF insideNewest = projectLogical(view, QVector3D(2.5f, 0, 0));
        const QPointF gap = projectLogical(view, QVector3D(3.5f, 0, 0));
        QVERIFY(colorDistance(colorAtLogical(conical, insideNewest, dpr), background) > 5);
        QCOMPARE(colorAtLogical(conical, gap, dpr), background);
        QVERIFY(conical != tangent && conical != slow);

        scroll(view, {0, -960});
        const QImage zoomed = view.grab().toImage();
        const QPointF zoomedInside = projectLogical(view, QVector3D(2.5f, 0, 0));
        const QPointF zoomedGap = projectLogical(view, QVector3D(3.5f, 0, 0));
        QVERIFY(colorDistance(colorAtLogical(zoomed, zoomedInside, dpr), background) > 3);
        QCOMPARE(colorAtLogical(zoomed, zoomedGap, dpr), background);
        QVERIFY(zoomed != conical);
    }
    void resolutionHeldCompositionAndRecalculation()
    {
        const int levels[]{1, 2, 5, 10};
        const int visibleCounts[]{10, 15, 30, 55};
        constexpr int chosenIndex = 3;
        const QColor chosen = Colors::chosenColor(chosenIndex);
        struct ModeCase
        {
            bool alternating;
            bool complementaryDisplay;
        };
        const ModeCase modes[]{{false, false}, {false, true}, {true, true}, {true, false}};
        const double avStart = 2.5;
        const double avChanged = 0.75;

        for (int levelIndex = 0; levelIndex < 4; ++levelIndex) {
            const int level = levels[levelIndex];
            for (const ModeCase &mode : modes) {
                FixtureView view;
                view.resize(320, 240);
                view.show();
                QVERIFY(QTest::qWaitForWindowExposed(&view));
                const double dpr = view.devicePixelRatioF();

                view.setChosenColorIndex(chosenIndex);
                view.setAv(avStart);
                view.setAlternatingEnabled(mode.alternating);
                view.setComplementaryDisplayEnabled(mode.complementaryDisplay);
                view.setResolution(level);
                view.setSimulationFrame(600);
                view.setPhase(RunPhase::Held);

                checkHeldGeometry(avStart, level);
                const auto held = simulationGeometry(600, avStart, level);
                RenderedTotals totals;
                checkRenderedImpulses(held, mode.alternating, chosenIndex, mode.complementaryDisplay,
                                      &totals);
                if (!mode.alternating) {
                    QCOMPARE(totals.rendered, 10 * level);
                    QCOMPARE(totals.chosen, 10 * level);
                    QCOMPARE(totals.complementary, 0);
                } else if (mode.complementaryDisplay) {
                    QCOMPARE(totals.rendered, 10 * level);
                    QCOMPARE(totals.chosen, 5 * level);
                    QCOMPARE(totals.complementary, 5 * level);
                } else {
                    QCOMPARE(totals.rendered, 5 * (level + 1));
                    QCOMPARE(totals.rendered, visibleCounts[levelIndex]);
                    QCOMPARE(totals.chosen, totals.rendered);
                    QCOMPARE(totals.complementary, 0);
                }
                QCOMPARE(view.phase(), RunPhase::Held);
                QCOMPARE(view.simulationFrame(), qint64(600));
                QCOMPARE(view.jelenpontColor(), chosen);
                QVERIFY(view.previewCircles().isEmpty());
                QVERIFY(near(view.frame()->pointPositionWorld.x(), float(avStart * 10.0), 1e-4f));

                QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                         referenceScene(view.size(), 600, avStart, dpr, level, mode.alternating,
                                        chosenIndex, mode.complementaryDisplay, RunPhase::Held));

                view.setAv(avChanged);
                QCOMPARE(view.av(), avChanged);
                QCOMPARE(view.resolution(), level);
                QCOMPARE(view.simulationFrame(), qint64(600));
                QCOMPARE(view.phase(), RunPhase::Held);
                QCOMPARE(view.jelenpontColor(), chosen);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QVERIFY(view.previewCircles().isEmpty());
                checkHeldGeometry(avChanged, level);
                const auto recomputed = simulationGeometry(600, avChanged, level);
                QCOMPARE(int(recomputed.waves.size()), 10 * level);
                for (int k = 0; k < 10 * level; ++k) {
                    const auto index = static_cast<std::size_t>(k);
                    QVERIFY(near(recomputed.waves[index].radius, held.waves[index].radius));
                    QVERIFY(near(recomputed.waves[index].centerX,
                                 avChanged * held.waves[index].emissionTime));
                    QCOMPARE(recomputed.waves[index].emission, qint64(k));
                    QCOMPARE(recomputed.waves[index].resolution, level);
                }
                RenderedTotals avTotals;
                checkRenderedImpulses(recomputed, mode.alternating, chosenIndex,
                                      mode.complementaryDisplay, &avTotals);
                QCOMPARE(avTotals.rendered, totals.rendered);
                QCOMPARE(avTotals.chosen, totals.chosen);
                QCOMPARE(avTotals.complementary, totals.complementary);
                QVERIFY(near(view.frame()->pointPositionWorld.x(), float(avChanged * 10.0), 1e-4f));
                view.setAv(-1.0);
                view.setAv(std::numeric_limits<double>::infinity());
                QCOMPARE(view.av(), avChanged);

                const int nextLevel = level == 1 ? 2 : level == 2 ? 5 : level == 5 ? 10 : 1;
                view.setResolution(nextLevel);
                QCOMPARE(view.resolution(), nextLevel);
                QCOMPARE(view.av(), avChanged);
                QCOMPARE(view.simulationFrame(), qint64(600));
                QCOMPARE(view.phase(), RunPhase::Held);
                QCOMPARE(view.jelenpontColor(), chosen);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QVERIFY(view.previewCircles().isEmpty());
                checkHeldGeometry(avChanged, nextLevel);
                const auto resized = simulationGeometry(600, avChanged, nextLevel);
                QCOMPARE(int(resized.waves.size()), 10 * nextLevel);
                QVERIFY(resized.waves.back().emissionTime < 10.0);
                RenderedTotals resizedTotals;
                checkRenderedImpulses(resized, mode.alternating, chosenIndex,
                                      mode.complementaryDisplay, &resizedTotals);
                if (!mode.alternating) {
                    QCOMPARE(resizedTotals.rendered, 10 * nextLevel);
                    QCOMPARE(resizedTotals.chosen, 10 * nextLevel);
                    QCOMPARE(resizedTotals.complementary, 0);
                } else if (mode.complementaryDisplay) {
                    QCOMPARE(resizedTotals.rendered, 10 * nextLevel);
                    QCOMPARE(resizedTotals.chosen, 5 * nextLevel);
                    QCOMPARE(resizedTotals.complementary, 5 * nextLevel);
                } else {
                    QCOMPARE(resizedTotals.rendered, 5 * (nextLevel + 1));
                    QCOMPARE(resizedTotals.chosen, resizedTotals.rendered);
                    QCOMPARE(resizedTotals.complementary, 0);
                }
                QVERIFY(near(view.frame()->pointPositionWorld.x(), float(avChanged * 10.0), 1e-4f));
            }
        }
    }
    void resolutionAlternatingCadenceAndRecalculation()
    {
        const int levels[]{1, 2, 5, 10};
        constexpr int chosenIndex = 4;
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        struct ModeCase
        {
            bool alternating;
            bool complementaryDisplay;
        };
        const ModeCase modes[]{{false, false}, {false, true}, {true, true}, {true, false}};
        const qint64 frames[]={0, 30, 59, 60, 61, 89, 90, 91, 179, 180, 599, 600};
        const double probeAv = 0.75;

        FixtureView probe;
        probe.resize(400, 300);
        for (int level : levels) {
            probe.setChosenColorIndex(chosenIndex);
            probe.setResolution(level);
            probe.setAv(probeAv);
            for (const ModeCase &mode : modes) {
                probe.setAlternatingEnabled(mode.alternating);
                probe.setComplementaryDisplayEnabled(mode.complementaryDisplay);
                for (qint64 frame : frames) {
                    probe.setSimulationFrame(frame);
                    const RunPhase phase = frame == 0 ? RunPhase::Stopped
                                                      : frame == finalFrame ? RunPhase::Held
                                                                            : RunPhase::Running;
                    probe.setPhase(phase);
                    checkGeometryAtFrame(frame, probeAv, level);
                    const auto geometry = simulationGeometry(frame, probeAv, level);
                    RenderedTotals totals;
                    checkRenderedImpulses(geometry, mode.alternating, chosenIndex,
                                          mode.complementaryDisplay, &totals);
                    if (!mode.alternating || mode.complementaryDisplay)
                        QCOMPARE(totals.rendered, int(geometry.waves.size()));
                    if (frame == 0) {
                        QCOMPARE(totals.rendered, 0);
                        QVERIFY(!probe.previewCircles().isEmpty());
                    } else {
                        QVERIFY(probe.previewCircles().isEmpty());
                    }
                    if (frame == finalFrame) {
                        QCOMPARE(int(geometry.waves.size()), 10 * level);
                        if (mode.alternating && !mode.complementaryDisplay) {
                            QCOMPARE(totals.rendered, 5 * (level + 1));
                            QCOMPARE(totals.chosen, totals.rendered);
                            QCOMPARE(totals.complementary, 0);
                        } else if (mode.alternating && mode.complementaryDisplay) {
                            QCOMPARE(totals.rendered, 10 * level);
                            QCOMPARE(totals.chosen, 5 * level);
                            QCOMPARE(totals.complementary, 5 * level);
                        } else {
                            QCOMPARE(totals.rendered, 10 * level);
                            QCOMPARE(totals.chosen, 10 * level);
                            QCOMPARE(totals.complementary, 0);
                        }
                    }
                    const qint64 impulse =
                        std::clamp<qint64>(frame, 0, finalFrame) / framesPerSecond;
                    const QColor expectedPoint =
                        mode.alternating && impulse % 2 == 1 ? complementary : chosen;
                    QCOMPARE(probe.jelenpontColor(), expectedPoint);
                }
            }
        }

        struct StateCase
        {
            RunPhase phase;
            qint64 frame;
        };
        const StateCase states[]{
            {RunPhase::Stopped, 0},
            {RunPhase::Running, 30},
            {RunPhase::Paused, 90},
            {RunPhase::Held, 600},
        };
        const double avStart = 0.5;
        const double avChanged = 2.0;
        for (int level : levels) {
            FixtureView view;
            view.resize(600, 400);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const double dpr = view.devicePixelRatioF();
            view.setChosenColorIndex(chosenIndex);
            view.setAlternatingEnabled(true);
            const bool complementaryDisplay = level == 1 || level == 5;
            view.setComplementaryDisplayEnabled(complementaryDisplay);
            for (const StateCase &state : states) {
                view.setResolution(level);
                view.setSimulationFrame(0);
                view.setPhase(RunPhase::Stopped);
                view.setAv(avStart);
                view.setSimulationFrame(state.frame);
                view.setPhase(state.phase);
                const auto initialPreview = view.previewCircles();
                const bool complementaryPhase =
                    ((std::clamp<qint64>(state.frame, 0, finalFrame) / framesPerSecond) % 2) == 1;
                const QColor phaseColor = complementaryPhase ? complementary : chosen;
                QCOMPARE(view.jelenpontColor(), phaseColor);
                const auto beforeFrame = *view.frame();
                const qint64 beforeFrameIndex = view.simulationFrame();
                const RunPhase beforePhase = view.phase();

                view.setAv(avChanged);
                QCOMPARE(view.av(), avChanged);
                QCOMPARE(view.resolution(), level);
                QCOMPARE(view.simulationFrame(), beforeFrameIndex);
                QCOMPARE(view.phase(), beforePhase);
                QCOMPARE(view.jelenpontColor(), phaseColor);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QCOMPARE(view.chosenColor(), chosen);
                QCOMPARE(view.complementaryColor(), complementary);
                QCOMPARE(view.frame()->worldToView, beforeFrame.worldToView);
                QCOMPARE(view.frame()->projection, beforeFrame.projection);
                QVERIFY(near(view.frame()->pointPositionWorld.x(),
                             float(avChanged * state.frame / double(framesPerSecond)), 1e-4f));
                checkGeometryAtFrame(state.frame, avChanged, level);
                const auto afterAvGeometry = simulationGeometry(state.frame, avChanged, level);
                RenderedTotals afterAvTotals;
                checkRenderedImpulses(afterAvGeometry, true, chosenIndex, complementaryDisplay,
                                      &afterAvTotals);
                if (state.phase == RunPhase::Held) {
                    QCOMPARE(int(afterAvGeometry.waves.size()), 10 * level);
                    if (complementaryDisplay) {
                        QCOMPARE(afterAvTotals.rendered, 10 * level);
                        QCOMPARE(afterAvTotals.chosen, 5 * level);
                        QCOMPARE(afterAvTotals.complementary, 5 * level);
                    } else {
                        QCOMPARE(afterAvTotals.rendered, 5 * (level + 1));
                        QCOMPARE(afterAvTotals.chosen, afterAvTotals.rendered);
                        QCOMPARE(afterAvTotals.complementary, 0);
                    }
                }
                const auto afterAvPreview = view.previewCircles();
                if (state.phase == RunPhase::Stopped && state.frame == 0) {
                    QCOMPARE(afterAvPreview.size(), initialPreview.size());
                    for (int i = 0; i < afterAvPreview.size(); ++i) {
                        QVERIFY(afterAvPreview[i].center != initialPreview[i].center);
                        QVERIFY(near(afterAvPreview[i].radius, initialPreview[i].radius));
                    }
                } else {
                    QVERIFY(afterAvPreview.isEmpty());
                }
                view.setAv(-1.0);
                view.setAv(std::numeric_limits<double>::infinity());
                QCOMPARE(view.av(), avChanged);
                QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                         referenceScene(view.size(), state.frame, avChanged, dpr, level, true,
                                        chosenIndex, complementaryDisplay, state.phase));

                const int nextLevel = level == 2 ? 5 : level == 5 ? 10 : level == 10 ? 1 : 2;
                view.setResolution(nextLevel);
                QCOMPARE(view.resolution(), nextLevel);
                QCOMPARE(view.av(), avChanged);
                QCOMPARE(view.simulationFrame(), beforeFrameIndex);
                QCOMPARE(view.phase(), beforePhase);
                QCOMPARE(view.jelenpontColor(), phaseColor);
                QCOMPARE(view.chosenColorIndex(), chosenIndex);
                QCOMPARE(view.chosenColor(), chosen);
                QCOMPARE(view.complementaryColor(), complementary);
                checkGeometryAtFrame(state.frame, avChanged, nextLevel);
                const auto afterResGeometry = simulationGeometry(state.frame, avChanged, nextLevel);
                RenderedTotals afterResTotals;
                checkRenderedImpulses(afterResGeometry, true, chosenIndex, complementaryDisplay,
                                      &afterResTotals);
                if (state.phase == RunPhase::Held) {
                    QCOMPARE(int(afterResGeometry.waves.size()), 10 * nextLevel);
                    if (complementaryDisplay) {
                        QCOMPARE(afterResTotals.rendered, 10 * nextLevel);
                        QCOMPARE(afterResTotals.chosen, 5 * nextLevel);
                        QCOMPARE(afterResTotals.complementary, 5 * nextLevel);
                    } else {
                        QCOMPARE(afterResTotals.rendered, 5 * (nextLevel + 1));
                        QCOMPARE(afterResTotals.chosen, afterResTotals.rendered);
                        QCOMPARE(afterResTotals.complementary, 0);
                    }
                }
                const auto afterResPreview = view.previewCircles();
                QCOMPARE(afterResPreview.size(), afterAvPreview.size());
                for (int i = 0; i < afterResPreview.size(); ++i) {
                    QVERIFY(near(afterResPreview[i].center.x(), afterAvPreview[i].center.x()));
                    QVERIFY(near(afterResPreview[i].center.y(), afterAvPreview[i].center.y()));
                    QVERIFY(near(afterResPreview[i].radius, afterAvPreview[i].radius));
                }
                QCOMPARE(sceneRegion(view.grab().toImage(), dpr, 80),
                         referenceScene(view.size(), state.frame, avChanged, dpr, nextLevel, true,
                                        chosenIndex, complementaryDisplay, state.phase));
            }
        }
    }
    void translucentSurfaces()
    {
        FixtureView view;
        view.resize(320, 240);
        const auto background = view.frame()->background;
        view.setPhase(RunPhase::Running);
        view.setSimulationFrame(40);
        const auto inner = view.grab().toImage();
        const QPoint center(qRound(inner.width() / 2.0), qRound(inner.height() / 2.0));
        // The surface normal facing the light receives full turquoise at 20% opacity.
        const auto sample = inner.pixelColor(center + QPoint(14, -22));
        QVERIFY(std::abs(sample.red() - 15) <= 1);
        QVERIFY(std::abs(sample.green() - 49) <= 1);
        QVERIFY(std::abs(sample.blue() - 51) <= 1);
        QCOMPARE(inner.pixelColor(center + QPoint(42, 0)), background);
        // Moving away from the light gives a subtle falloff without a bright rim.
        int previous = sample.green();
        for (QPoint offset : {QPoint(-4, 6), QPoint(-10, 15), QPoint(-15, 22), QPoint(-21, 31)}) {
            const int green = inner.pixelColor(center + offset).green();
            QVERIFY(green < previous);
            previous = green;
        }
        QVERIFY(sample.green() - previous >= 10 && sample.green() - previous <= 24);

        view.setSimulationFrame(50);
        scroll(view, {0, 960});
        const auto outer = view.grab().toImage(); // radius 100 alone
        scroll(view, {0, -960});
        view.setSimulationFrame(100);
        const auto both = view.grab().toImage(); // radii 40 and 100
        for (QPoint offset : {QPoint(-8, 0), QPoint(10, -14), QPoint(-18, 19)}) {
            const QPoint p = center + offset;
            const int contribution = both.pixelColor(p).green() - outer.pixelColor(p).green();
            QVERIFY(contribution > 0);
            QVERIFY(std::abs(contribution - 0.8 * (inner.pixelColor(p).green() - background.green())) <= 2);
        }
        QCOMPARE(both.pixelColor(center + QPoint(60, 0)), outer.pixelColor(center + QPoint(60, 0)));
    }
    void surfaceAcrossViewportBoundary()
    {
        FixtureView view;
        view.resize(QSize(320, 240) / view.devicePixelRatioF());
        scroll(view, {0, 2880}); // 8x zoom: the first rim crosses the last corner near frame 25.
        const auto sample = [&view](qint64 frame) {
            view.setSimulationFrame(frame);
            const auto image = view.grab().toImage();
            return image.pixelColor(qRound(image.width() / 2.0) + 32, qRound(image.height() / 2.0)).green();
        };
        const int before = sample(24);
        QVERIFY(before > 35 && before < 50);
        QVERIFY(std::abs(sample(26) - before) <= 2);

        const int single = sample(40); // radius 320, beyond the entire viewport
        const int nested = sample(100); // radii 320 and 800
        QVERIFY(nested > single + 20);
        view.resize(QSize(640, 480) / view.devicePixelRatioF());
        QVERIFY(std::abs(sample(40) - single) <= 1);
        QVERIFY(std::abs(sample(100) - nested) <= 1);

        view.resize(QSize(320, 240) / view.devicePixelRatioF());
        view.setSimulationFrame(40);
        const auto lit = view.grab().toImage();
        const QPoint center(qRound(lit.width() / 2.0), qRound(lit.height() / 2.0));
        const QPoint left = center - QPoint(120, 0);
        QVERIFY(lit.pixelColor(center + QPoint(120, 0)).green() > lit.pixelColor(left).green() + 2);
        QTest::mousePress(&view, Qt::LeftButton, {}, {10, 10});
        QTest::mouseMove(&view, {130, 10});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {130, 10});
        QVERIFY(view.grab().toImage().pixelColor(left).green() < lit.pixelColor(left).green() - 5);
    }
    void projectedShells()
    {
        FixtureView view;
        view.resize(400, 320);
        const auto initial = view.grab().toImage();
        view.setSimulationFrame(1);
        QVERIFY(view.grab().toImage() != initial);
        view.setSimulationFrame(75);
        const auto before = view.grab().toImage();
        checkSurfaceEdge(before, 15);
        checkSurfaceEdge(before, 75);
        scroll(view, {0, 960});
        const auto zoomed = view.grab().toImage();
        checkSurfaceEdge(zoomed, 30);
        checkSurfaceEdge(zoomed, 150);
        view.setSimulationFrame(76);
        const auto next = view.grab().toImage();
        checkSurfaceEdge(next, 32);
        checkSurfaceEdge(next, 152);
        QTest::mousePress(&view, Qt::LeftButton, {}, {200, 160});
        QTest::mouseMove(&view, {320, 160});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {320, 160});
        const auto rotated = view.grab().toImage();
        // Orbit moves the fixed world light toward the right in view space.
        const QPoint center(qRound(next.width() / 2.0), qRound(next.height() / 2.0));
        const QPoint left = center - QPoint(85, 0);
        QVERIFY(rotated.pixelColor(left).green() < next.pixelColor(left).green() - 5);
        checkSurfaceEdge(rotated, 32);
        checkSurfaceEdge(rotated, 152);
    }
    void previewCircleGeometry()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));

        const auto verify = [&](int count, double av) {
            view.setPreviewCount(count);
            view.setAv(av);
            const auto scene = view.frame();
            QVERIFY(scene);
            const QPointF origin = projectLogical(view, QVector3D());
            const QVector3D xAxis = scene->worldToView.mapVector(QVector3D(1, 0, 0));
            const QPointF axis(xAxis.x(), -xAxis.y());
            const auto circles = view.previewCircles();
            QCOMPARE(circles.size(), count);
            for (int i = 0; i < count; ++i) {
                const double radius = 30.0 * (i + 1) / count;
                QVERIFY(std::abs(circles[i].radius - radius) < 1e-9);
                const QPointF expected = origin - axis * (av * radius);
                QVERIFY(std::abs(circles[i].center.x() - expected.x()) < 1e-6);
                QVERIFY(std::abs(circles[i].center.y() - expected.y()) < 1e-6);
                if (av == 0.0) {
                    QVERIFY(std::abs(circles[i].center.x() - origin.x()) < 1e-6);
                    QVERIFY(std::abs(circles[i].center.y() - origin.y()) < 1e-6);
                }
                if (av == 1.0) {
                    const QPointF forward = circles[i].center + axis * radius;
                    QVERIFY(std::abs(forward.x() - origin.x()) < 1e-6);
                    QVERIFY(std::abs(forward.y() - origin.y()) < 1e-6);
                }
            }
        };

        for (int count : {3, 4, 5}) {
            for (double av : {0.0, 0.25, 0.5, 1.0, 1.5, 7.25})
                verify(count, av);
        }
        verify(4, 0.5);
        QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
        QTest::mouseMove(&view, {100, 60});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {100, 60});
        verify(4, 0.5);
        scroll(view, {0, 120});
        verify(4, 0.5);

        view.setPhase(RunPhase::Running);
        QVERIFY(view.previewCircles().isEmpty());
        view.setPhase(RunPhase::Paused);
        QVERIFY(view.previewCircles().isEmpty());
        view.setPhase(RunPhase::Held);
        QVERIFY(view.previewCircles().isEmpty());
        view.setPhase(RunPhase::Stopped);
        QCOMPARE(view.previewCircles().size(), 4);
        view.setSimulationFrame(1);
        QVERIFY(view.previewCircles().isEmpty());
        view.setSimulationFrame(0);
        QCOMPARE(view.previewCircles().size(), 4);
    }
};

QTEST_MAIN(GuiRenderingTest)
#include "gui-rendering-test.moc"
