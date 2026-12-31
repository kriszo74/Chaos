// Created by GPT-6.3 Astra; split by topic for story 4.1 by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "gui-test-support.h"

void sessionPopupAccessibilityFocus();
void sessionPopupEffectsCoexistence();

class GuiPopupTest : public QObject
{
    Q_OBJECT

private slots:
    void sessionPopupAccessibilityFocusTest() { sessionPopupAccessibilityFocus(); }
    void sessionPopupEffectsCoexistenceTest() { sessionPopupEffectsCoexistence(); }
    void popupColorControl()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QCOMPARE(view.chosenColorIndex(), 0);
        QCOMPARE(view.chosenColor(), QColor(0x40, 0xE0, 0xD0));
        QCOMPARE(view.complementaryColorIndex(), 5);
        QCOMPARE(view.complementaryColor(), QColor(0xFF, 0x52, 0x63));

        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        auto *popup = view.findChild<QWidget *>("source-popup");
        auto *label = view.findChild<QLabel *>("source-color-label");
        auto *group = view.findChild<QWidget *>("color-palette");
        QVERIFY(popup && label && group && popup->isVisible());
        QCOMPARE(popup->size(), QSize(244, 184));
        QCOMPARE(popup->findChildren<QLineEdit *>().size(), 1);
        QVERIFY(!colorSwatch(popup, 10));
        QVERIFY(!popup->findChild<QWidget *>("pair-preview"));
        QCOMPARE(label->text(), QString::fromUtf8("Szín"));
        QCOMPARE(label->geometry(), QRect(12, 44, 60, 16));
        QCOMPARE(group->accessibleName(), QStringLiteral("Color"));
        QCOMPARE(group->accessibleDescription(), QStringLiteral("Current color pair: Turquoise and Coral"));
        QCOMPARE(group->findChildren<QAbstractButton *>().size(), 10);

        const auto &palette = Colors::palette();
        for (int i = 0; i < 10; ++i) {
            auto *swatch = colorSwatch(popup, i);
            QVERIFY(swatch);
            QCOMPARE(swatch->parentWidget(), group);
            const QRect popupGeometry(swatch->mapTo(popup, QPoint(0, 0)), swatch->size());
            QCOMPARE(popupGeometry, QRect(44 + (i % 5) * 32, 64 + (i / 5) * 32, 28, 28));
            QCOMPARE(swatch->accessibleName(), palette[static_cast<std::size_t>(i)].name);
            QCOMPARE(swatch->accessibleDescription(),
                     QStringLiteral("Paired complementary: %1")
                         .arg(palette[static_cast<std::size_t>((i + 5) % 10)].name));
            QVERIFY(swatch->isCheckable());
            QCOMPARE(swatch->isChecked(), i == 0);
            QCOMPARE(swatch->cursor().shape(), Qt::PointingHandCursor);
        }

        const auto popupColor = [](QWidget *widget, const QPoint &logical) {
            const QImage image = widget->grab().toImage();
            const double scale = image.devicePixelRatio();
            return image.pixelColor(qRound(logical.x() * scale), qRound(logical.y() * scale));
        };
        QCOMPARE(popupColor(popup, {209, 53}), view.chosenColor());
        QCOMPARE(popupColor(popup, {225, 53}), view.complementaryColor());

        const QPoint opened = popup->pos();
        auto *orange = colorSwatch(popup, 6);
        QTest::mouseClick(orange, Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 6);
        QCOMPARE(view.chosenColor(), QColor(0xFF, 0x6C, 0x05));
        QCOMPARE(view.complementaryColorIndex(), 1);
        QCOMPARE(view.complementaryColor(), QColor(0x17, 0xC4, 0xFE));
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), opened);
        for (int i = 0; i < 10; ++i)
            QCOMPARE(colorSwatch(popup, i)->isChecked(), i == 6);
        QCOMPARE(group->accessibleDescription(), QStringLiteral("Current color pair: Orange and Sky blue"));
        QCOMPARE(popupColor(popup, {209, 53}), view.chosenColor());
        QCOMPARE(popupColor(popup, {225, 53}), view.complementaryColor());

        QTest::mouseClick(orange, Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 6);
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), opened);

        auto *skyBlue = colorSwatch(popup, 1);
        QTest::mouseClick(skyBlue, Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 1);
        QCOMPARE(view.complementaryColorIndex(), 6);
        QCOMPARE(group->accessibleDescription(), QStringLiteral("Current color pair: Sky blue and Orange"));
        QVERIFY(skyBlue->isChecked());

        const QPoint beforeRightClick = popup->pos();
        QTest::mouseClick(colorSwatch(popup, 3), Qt::RightButton);
        QCOMPARE(view.chosenColorIndex(), 1);
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), beforeRightClick);
        QTest::mouseClick(popup, Qt::RightButton, {}, {209, 53});
        QCOMPARE(view.chosenColorIndex(), 1);
        QVERIFY(popup->isVisible());

        QTest::keyClick(popup, Qt::Key_Escape);
        QVERIFY(!popup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        QVERIFY(popup->isVisible());
        QVERIFY(colorSwatch(popup, 1)->isChecked());
        QVERIFY(!colorSwatch(popup, 0)->isChecked());
        QCOMPARE(group->accessibleDescription(), QStringLiteral("Current color pair: Sky blue and Orange"));
        QCOMPARE(popupColor(popup, {209, 53}), view.chosenColor());
        QCOMPARE(popupColor(popup, {225, 53}), view.complementaryColor());

        QTest::mouseClick(&view, Qt::LeftButton, {}, {20, 20});
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.chosenColorIndex(), 1);

        view.setChosenColorIndex(7);
        QCOMPARE(view.chosenColorIndex(), 7);
        QCOMPARE(view.complementaryColorIndex(), 2);
        view.setChosenColorIndex(-3);
        QCOMPARE(view.chosenColorIndex(), 0);
        QCOMPARE(view.chosenColor(), QColor(0x40, 0xE0, 0xD0));
        QCOMPARE(view.complementaryColor(), QColor(0xFF, 0x52, 0x63));

        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        QVERIFY(popup->isVisible());
        QVERIFY(colorSwatch(popup, 0)->isChecked());
        for (int i = 1; i < 10; ++i)
            QVERIFY(!colorSwatch(popup, i)->isChecked());
        QCOMPARE(group->accessibleDescription(), QStringLiteral("Current color pair: Turquoise and Coral"));
        view.setChosenColorIndex(99);
        QCOMPARE(view.chosenColorIndex(), 0);
        QVERIFY(colorSwatch(popup, 0)->isChecked());
        QCOMPARE(view.chosenColor(), QColor(0x40, 0xE0, 0xD0));
        QCOMPARE(view.complementaryColor(), QColor(0xFF, 0x52, 0x63));
    }
    void colorControlKeyboardAndDirtyAv()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        auto *popup = view.findChild<QWidget *>("source-popup");
        auto *close = view.findChild<QToolButton *>("source-close");
        auto *slider = view.findChild<QSlider *>("av-slider");
        auto *field = view.findChild<QLineEdit *>("av-field");
        QVERIFY(popup && close && slider && field && popup->isVisible());
        QVERIFY(!field->hasFocus());
        QVERIFY(!colorSwatch(popup, 0)->hasFocus());
        QVERIFY(!colorSwatch(popup, 5)->hasFocus());

        const auto hasFocusRingAround = [&](int index) -> bool {
            auto *swatch = colorSwatch(popup, index);
            if (!swatch)
                return false;
            const QImage image = popup->grab().toImage();
            const double scale = image.devicePixelRatio();
            const QRect geometry(swatch->mapTo(popup, QPoint(0, 0)), swatch->size());
            const QPoint logical(geometry.x() + geometry.width() / 2, geometry.y() - 2);
            const QColor color = image.pixelColor(qRound(logical.x() * scale), qRound(logical.y() * scale));
            return color.red() < 140 && color.green() > 160 && color.blue() > 160;
        };

        close->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(close->hasFocus());
        QTest::keyClick(close, Qt::Key_Tab);
        QTRY_VERIFY(colorSwatch(popup, 0)->hasFocus());
        QVERIFY(hasFocusRingAround(0));

        QTest::keyClick(colorSwatch(popup, 0), Qt::Key_Tab);
        QTRY_VERIFY(slider->hasFocus());
        QTest::keyClick(slider, Qt::Key_Tab);
        QTRY_VERIFY(field->hasFocus());
        QTest::keyClick(field, Qt::Key_Backtab);
        QTRY_VERIFY(slider->hasFocus());
        QTest::keyClick(slider, Qt::Key_Backtab);
        QTRY_VERIFY(colorSwatch(popup, 0)->hasFocus());
        QTest::keyClick(colorSwatch(popup, 0), Qt::Key_Backtab);
        QTRY_VERIFY(close->hasFocus());

        auto *swatch0 = colorSwatch(popup, 0);
        swatch0->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(swatch0->hasFocus());
        QTest::keyClick(swatch0, Qt::Key_Right);
        QCOMPARE(view.chosenColorIndex(), 1);
        QTRY_VERIFY(colorSwatch(popup, 1)->hasFocus());
        QVERIFY(colorSwatch(popup, 1)->isChecked());
        QVERIFY(!swatch0->isChecked());
        QVERIFY(hasFocusRingAround(1));
        QTest::keyClick(colorSwatch(popup, 1), Qt::Key_Left);
        QCOMPARE(view.chosenColorIndex(), 0);
        QTRY_VERIFY(swatch0->hasFocus());
        QTest::keyClick(swatch0, Qt::Key_Left);
        QCOMPARE(view.chosenColorIndex(), 4);
        QTRY_VERIFY(colorSwatch(popup, 4)->hasFocus());
        QTest::keyClick(colorSwatch(popup, 4), Qt::Key_Right);
        QCOMPARE(view.chosenColorIndex(), 0);
        QTRY_VERIFY(swatch0->hasFocus());
        QTest::keyClick(swatch0, Qt::Key_Left);
        QCOMPARE(view.chosenColorIndex(), 4);
        QTest::keyClick(colorSwatch(popup, 4), Qt::Key_Down);
        QCOMPARE(view.chosenColorIndex(), 9);
        QTRY_VERIFY(colorSwatch(popup, 9)->hasFocus());
        QTest::keyClick(colorSwatch(popup, 9), Qt::Key_Up);
        QCOMPARE(view.chosenColorIndex(), 4);
        QTRY_VERIFY(colorSwatch(popup, 4)->hasFocus());
        QTest::keyClick(colorSwatch(popup, 4), Qt::Key_Home);
        QCOMPARE(view.chosenColorIndex(), 0);
        QTest::keyClick(colorSwatch(popup, 0), Qt::Key_End);
        QCOMPARE(view.chosenColorIndex(), 4);
        QTest::keyClick(colorSwatch(popup, 4), Qt::Key_Down);
        QCOMPARE(view.chosenColorIndex(), 9);
        QTest::keyClick(colorSwatch(popup, 9), Qt::Key_Home);
        QCOMPARE(view.chosenColorIndex(), 5);
        QTRY_VERIFY(colorSwatch(popup, 5)->hasFocus());
        QTest::keyClick(colorSwatch(popup, 5), Qt::Key_End);
        QCOMPARE(view.chosenColorIndex(), 9);
        QTRY_VERIFY(colorSwatch(popup, 9)->hasFocus());
        const QPoint opened = popup->pos();
        QTest::keyClick(colorSwatch(popup, 9), Qt::Key_Space);
        QCOMPARE(view.chosenColorIndex(), 9);
        QVERIFY(colorSwatch(popup, 9)->isChecked());
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), opened);
        QTest::keyClick(colorSwatch(popup, 9), Qt::Key_Return);
        QCOMPARE(view.chosenColorIndex(), 9);
        QVERIFY(popup->isVisible());
        QTest::keyClick(colorSwatch(popup, 9), Qt::Key_Enter);
        QCOMPARE(view.chosenColorIndex(), 9);
        QVERIFY(popup->isVisible());

        QTest::mouseClick(colorSwatch(popup, 0), Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 0);
        QTRY_VERIFY(colorSwatch(popup, 0)->hasFocus());
        QVERIFY(!hasFocusRingAround(0));
        QTest::keyClick(colorSwatch(popup, 0), Qt::Key_Right);
        QCOMPARE(view.chosenColorIndex(), 1);
        QTRY_VERIFY(colorSwatch(popup, 1)->hasFocus());
        QVERIFY(hasFocusRingAround(1));

        field->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(field->hasFocus());
        field->setText("1.25");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), 1.25);
        QCOMPARE(field->text(), QStringLiteral("1.25"));
        field->setText("9.99");
        QCOMPARE(view.av(), 1.25);
        auto *swatch3 = colorSwatch(popup, 3);
        QTest::mouseClick(swatch3, Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 3);
        QCOMPARE(view.av(), 1.25);
        QCOMPARE(field->text(), QStringLiteral("1.25"));
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->pos(), opened);
        QTRY_VERIFY(swatch3->hasFocus());

        field->setText("8.8");
        QTest::keyClick(swatch3, Qt::Key_Escape);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.chosenColorIndex(), 3);
        QCOMPARE(view.av(), 1.25);
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        QVERIFY(popup->isVisible());
        QCOMPARE(field->text(), QStringLiteral("1.25"));
        QVERIFY(colorSwatch(popup, 3)->isChecked());
    }
    void restartDoesNotPersistColor()
    {
        const QString probe = QCoreApplication::applicationDirPath() + "/chaos-session-probe";
        QVERIFY2(QFile::exists(probe), qPrintable(probe));
        const auto runProbe = [&](const QStringList &extra, QString &output) {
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
            output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
            return true;
        };
        QString selected;
        QString fresh;
        QString invalid;
        QVERIFY(runProbe({"--session-probe", "--session-probe-color", "--session-probe-set-color=5"}, selected));
        QCOMPARE(selected, QStringLiteral("av=0\ncolor=5"));
        QVERIFY(runProbe({"--session-probe", "--session-probe-color"}, fresh));
        QCOMPARE(fresh, QStringLiteral("av=0\ncolor=0"));
        QVERIFY(runProbe({"--session-probe", "--session-probe-color", "--session-probe-set-color=99"}, invalid));
        QCOMPARE(invalid, QStringLiteral("av=0\ncolor=0"));
    }
    void complementaryDisplayRecolor()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        const QColor background = view.frame()->background;
        constexpr int targetIndex = 4; // Rose chosen, Mint paired

        struct StateCase
        {
            RunPhase phase;
            qint64 frame;
        };
        const StateCase cases[] = {
            {RunPhase::Stopped, 0},
            {RunPhase::Running, 30},
            {RunPhase::Running, 105},
            {RunPhase::Paused, 135},
            {RunPhase::Held, 600},
        };

        for (const auto &c : cases) {
            view.setPhase(RunPhase::Stopped);
            view.setSimulationFrame(0);
            view.setChosenColorIndex(0);
            view.closeSourcePopup();
            view.setResolution(2);
            view.setAv(0.0);
            view.setAlternatingEnabled(true);
            view.setComplementaryDisplayEnabled(true);
            view.setSimulationFrame(c.frame);
            view.setPhase(c.phase);
            const qint64 beforeFrame = view.simulationFrame();
            const auto beforeGeometry = simulationGeometry(beforeFrame, view.av(), view.resolution());
            const QImage beforeImage = view.grab().toImage();
            const QPoint center(view.width() / 2, view.height() / 2);
            QTest::mouseClick(&view, Qt::LeftButton, {}, center);
            auto *popup = view.findChild<QWidget *>("source-popup");
            QVERIFY(popup && popup->isVisible());
            const QPoint popupPosition = popup->pos();
            auto *swatch = colorSwatch(popup, targetIndex);
            QVERIFY(swatch);
            QTest::mouseClick(swatch, Qt::LeftButton);

            QCOMPARE(view.chosenColorIndex(), targetIndex);
            QCOMPARE(view.chosenColor(), Colors::chosenColor(targetIndex));
            QCOMPARE(view.complementaryColor(), Colors::complementaryColor(targetIndex));
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), popupPosition);
            QCOMPARE(view.simulationFrame(), beforeFrame);
            QCOMPARE(view.resolution(), 2);
            QCOMPARE(view.av(), 0.0);
            QVERIFY(view.alternatingEnabled());
            QVERIFY(view.complementaryDisplayEnabled());

            const auto afterGeometry = simulationGeometry(view.simulationFrame(), view.av(), view.resolution());
            QCOMPARE(afterGeometry.waves.size(), beforeGeometry.waves.size());
            int renderedCount = 0;
            for (const auto &wave : afterGeometry.waves) {
                const ImpulseRendering rendering = impulseRendering(
                    wave, view.alternatingEnabled(), view.chosenColorIndex(), view.complementaryDisplayEnabled());
                QVERIFY(rendering.rendered);
                const int level = wave.resolution >= 1 ? wave.resolution : 1;
                const qint64 impulse = wave.emission / level;
                QCOMPARE(rendering.color, impulse % 2 == 0 ? Colors::chosenColor(targetIndex)
                                                           : Colors::complementaryColor(targetIndex));
                ++renderedCount;
            }
            QCOMPARE(renderedCount, int(beforeGeometry.waves.size()));

            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            const QImage afterImage = view.grab().toImage();
            QVERIFY(afterImage != beforeImage);

            FixtureView reference;
            reference.resize(view.size());
            reference.setPhase(RunPhase::Stopped);
            reference.setSimulationFrame(0);
            reference.setResolution(2);
            reference.setAv(0.0);
            reference.setAlternatingEnabled(true);
            reference.setComplementaryDisplayEnabled(true);
            reference.setChosenColorIndex(targetIndex);
            reference.setSimulationFrame(c.frame);
            reference.setPhase(c.phase);
            reference.closeSourcePopup();
            const QImage referenceImage = reference.grab().toImage();
            QCOMPARE(afterImage, referenceImage);

            const qint64 bounded = std::clamp<qint64>(c.frame, 0, finalFrame);
            const bool complementaryPhase = ((bounded / framesPerSecond) % 2) == 1;
            QCOMPARE(view.jelenpontColor(), complementaryPhase ? Colors::complementaryColor(targetIndex)
                                                               : Colors::chosenColor(targetIndex));
            if (c.frame > 0) {
                const int shellOffset = std::min<int>(40, std::max<int>(12, int(c.frame / 2)));
                const QPointF shellPoint(center.x(), center.y() - shellOffset);
                const QColor beforeShell = colorAtLogical(beforeImage, shellPoint, dpr);
                const QColor afterShell = colorAtLogical(afterImage, shellPoint, dpr);
                const QColor referenceShell = colorAtLogical(referenceImage, shellPoint, dpr);
                QVERIFY(colorDistance(beforeShell, background) > 5);
                QVERIFY(colorDistance(afterShell, background) > 5);
                QVERIFY(afterShell != beforeShell);
                QCOMPARE(afterShell, referenceShell);
            }
            if (c.phase == RunPhase::Stopped && c.frame == 0) {
                QVERIFY(!view.previewCircles().isEmpty());
                const QColor peak = strongestPixelNear(afterImage, previewTopPoint(view, 0.0), dpr, background);
                const QColor expectedChosen = compositeOver(background, view.chosenColor(), 166.0 / 255.0);
                const QColor expectedComplementary =
                    compositeOver(background, view.complementaryColor(), 166.0 / 255.0);
                QVERIFY(colorDistance(peak, expectedChosen) < colorDistance(peak, expectedComplementary));
                QVERIFY(colorDistance(peak, expectedChosen) < colorDistance(peak, background));
            }
        }
    }
    void paletteFallbackAndRetention()
    {
        FixtureView view;
        view.resize(640, 480);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setChosenColorIndex(7);
        QCOMPARE(view.chosenColorIndex(), 7);
        QCOMPARE(view.complementaryColorIndex(), 2);
        QCOMPARE(view.chosenColor(), QColor(0xE8, 0xC1, 0x22));
        QCOMPARE(view.complementaryColor(), QColor(0x1D, 0x8D, 0xFF));
        view.setAv(0.25);

        QTest::mouseClick(&view, Qt::LeftButton, {}, {320, 240});
        auto *popup = view.findChild<QWidget *>("source-popup");
        auto *field = view.findChild<QLineEdit *>("av-field");
        QVERIFY(popup && field && popup->isVisible());
        QVERIFY(colorSwatch(popup, 7)->isChecked());
        QCOMPARE(popup->findChild<QWidget *>("color-palette")->accessibleDescription(),
                 QStringLiteral("Current color pair: Amber and Azure"));
        const QPoint opened = popup->pos();

        view.setPhase(RunPhase::Running);
        QCOMPARE(view.chosenColorIndex(), 7);
        QCOMPARE(view.complementaryColorIndex(), 2);
        QVERIFY(!popup->isVisible());
        view.setPhase(RunPhase::Paused);
        QCOMPARE(view.chosenColorIndex(), 7);
        view.setSimulationFrame(600);
        view.setPhase(RunPhase::Held);
        QCOMPARE(view.chosenColorIndex(), 7);
        QCOMPARE(view.chosenColor(), QColor(0xE8, 0xC1, 0x22));
        view.setPhase(RunPhase::Stopped);
        view.setSimulationFrame(0);
        QCOMPARE(view.chosenColorIndex(), 7);
        QCOMPARE(view.av(), 0.25);

        QTest::mouseClick(&view, Qt::LeftButton, {}, {320, 240});
        QVERIFY(popup->isVisible());
        QVERIFY(colorSwatch(popup, 7)->isChecked());
        QCOMPARE(popup->pos(), opened);
        view.setAv(1.5);
        QCOMPARE(view.chosenColorIndex(), 7);
        QCOMPARE(field->text(), QStringLiteral("1.5"));
        QVERIFY(colorSwatch(popup, 7)->isChecked());
        QCOMPARE(popup->pos(), opened);

        auto clockOwner = EmissionClock::open(view, clockConfig(FrameHandling::Drop));
        QVERIFY(clockOwner);
        EmissionClock &clock = *clockOwner;
        view.setAv(1.5);
        clock.toggle();
        QVERIFY(clock.isRunning());
        QCOMPARE(view.chosenColorIndex(), 7);
        QVERIFY(!popup->isVisible());
        clock.stop();
        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QCOMPARE(view.chosenColorIndex(), 7);
        QCOMPARE(view.chosenColor(), QColor(0xE8, 0xC1, 0x22));
        QCOMPARE(view.complementaryColor(), QColor(0x1D, 0x8D, 0xFF));
        QCOMPARE(view.av(), 1.5);

        for (int i = 0; i < 10; ++i)
            view.setChosenColorIndex(i);
        QCOMPARE(view.chosenColorIndex(), 9);
        QCOMPARE(view.chosenColor(), QColor(0x39, 0xEF, 0x90));
        QCOMPARE(view.complementaryColorIndex(), 4);
        QCOMPARE(view.complementaryColor(), QColor(0xF8, 0x52, 0xB4));

        view.setChosenColorIndex(-7);
        QCOMPARE(view.chosenColorIndex(), 0);
        QCOMPARE(view.chosenColor(), QColor(0x40, 0xE0, 0xD0));
        QCOMPARE(view.complementaryColor(), QColor(0xFF, 0x52, 0x63));
        view.setChosenColorIndex(10);
        QCOMPARE(view.chosenColorIndex(), 0);
        view.setChosenColorIndex(9999);
        QCOMPARE(view.chosenColorIndex(), 0);

        FixtureView fresh;
        QCOMPARE(fresh.chosenColorIndex(), 0);
        QCOMPARE(fresh.chosenColor(), QColor(0x40, 0xE0, 0xD0));
        QCOMPARE(fresh.complementaryColor(), QColor(0xFF, 0x52, 0x63));
        QCOMPARE(fresh.av(), 0.0);
    }
    void immediateRecolorAcrossStates()
    {
        FixtureView view;
        view.resize(640, 480);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const double dpr = view.devicePixelRatioF();
        const QColor background = view.frame()->background;
        auto *popup = view.findChild<QWidget *>("source-popup");
        QVERIFY(popup);

        struct StateCase
        {
            RunPhase phase;
            qint64 frame;
            int resolution;
            int from;
            int to;
        };
        const StateCase cases[] = {
            {RunPhase::Stopped, 0, 2, 0, 1},
            {RunPhase::Running, 30, 5, 1, 3},
            {RunPhase::Running, 90, 10, 3, 7},
            {RunPhase::Running, 0, 2, 7, 5},
            {RunPhase::Paused, 90, 5, 5, 9},
            {RunPhase::Held, 600, 10, 9, 0},
        };

        for (const auto &c : cases) {
            view.setPhase(RunPhase::Stopped);
            view.setSimulationFrame(0);
            view.setResolution(c.resolution);
            view.setAlternatingEnabled(true);
            view.setAv(0.0);
            view.setChosenColorIndex(c.from);
            view.setSimulationFrame(c.frame);
            view.setPhase(c.phase);
            view.closeSourcePopup();
            QVERIFY(!popup->isVisible());
            const QImage beforeSceneImage = view.grab().toImage();

            QTest::mouseClick(&view, Qt::LeftButton, {}, {view.width() / 2, view.height() / 2});
            QVERIFY(popup->isVisible());
            const QPoint beforePopupPosition = popup->pos();
            const auto beforeScene = *view.frame();
            const qint64 beforeFrame = view.simulationFrame();
            const double beforeAv = view.av();
            const int beforeResolution = view.resolution();
            const bool beforeAlternating = view.alternatingEnabled();
            const auto beforeGeometry = simulationGeometry(beforeFrame, beforeAv, beforeResolution);
            const auto beforePreview = view.previewCircles();
            auto *swatch = colorSwatch(popup, c.to);
            QVERIFY(swatch);
            QTest::mouseClick(swatch, Qt::LeftButton);

            QCOMPARE(view.chosenColorIndex(), c.to);
            QCOMPARE(view.chosenColor(), Colors::chosenColor(c.to));
            QCOMPARE(view.complementaryColor(), Colors::complementaryColor(c.to));
            QVERIFY(popup->isVisible());
            QCOMPARE(popup->pos(), beforePopupPosition);
            QCOMPARE(view.simulationFrame(), beforeFrame);
            QCOMPARE(view.av(), beforeAv);
            QCOMPARE(view.resolution(), beforeResolution);
            QCOMPARE(view.alternatingEnabled(), beforeAlternating);

            const auto afterScene = *view.frame();
            QCOMPARE(afterScene.worldToView, beforeScene.worldToView);
            QCOMPARE(afterScene.projection, beforeScene.projection);
            QCOMPARE(afterScene.pointPositionWorld, beforeScene.pointPositionWorld);
            QCOMPARE(afterScene.lightPositionWorld, beforeScene.lightPositionWorld);
            QCOMPARE(afterScene.shadowsEnabled, beforeScene.shadowsEnabled);
            QCOMPARE(afterScene.background, beforeScene.background);

            const auto afterGeometry = simulationGeometry(view.simulationFrame(), view.av(), view.resolution());
            QCOMPARE(afterGeometry.waves.size(), beforeGeometry.waves.size());
            QVERIFY(near(afterGeometry.sourceX, beforeGeometry.sourceX));
            for (std::size_t i = 0; i < beforeGeometry.waves.size(); ++i) {
                const auto &afterWave = afterGeometry.waves[i];
                const auto &beforeWave = beforeGeometry.waves[i];
                QCOMPARE(afterWave.emission, beforeWave.emission);
                QCOMPARE(afterWave.resolution, beforeWave.resolution);
                QVERIFY(near(afterWave.emissionTime, beforeWave.emissionTime));
                QVERIFY(near(afterWave.centerX, beforeWave.centerX));
                QVERIFY(near(afterWave.radius, beforeWave.radius));
            }

            // The rendered impulse set/count is unchanged, every rendered sphere takes the
            // new chosen color, and complementary impulse interiors stay omitted.
            int beforeRenderedCount = 0;
            for (const auto &wave : beforeGeometry.waves)
                if (impulseRendering(wave, beforeAlternating, c.from, false).rendered)
                    ++beforeRenderedCount;
            int afterRenderedCount = 0;
            for (const auto &wave : afterGeometry.waves) {
                const int level = wave.resolution >= 1 ? wave.resolution : 1;
                const qint64 impulse = wave.emission / level;
                const bool complementaryInterior = (impulse % 2) == 1 && (wave.emission % level) != 0;
                const ImpulseRendering rendering =
                    impulseRendering(wave, view.alternatingEnabled(), view.chosenColorIndex(), false);
                if (complementaryInterior)
                    QVERIFY(!rendering.rendered);
                if (!rendering.rendered)
                    continue;
                ++afterRenderedCount;
                QCOMPARE(rendering.color, Colors::chosenColor(c.to));
                QVERIFY(rendering.color != view.complementaryColor());
            }
            QCOMPARE(afterRenderedCount, beforeRenderedCount);
            if (c.frame == finalFrame)
                QCOMPARE(afterRenderedCount, 5 * (c.resolution + 1));
            else if (c.frame > 0)
                QVERIFY(afterRenderedCount > 0);
            else
                QCOMPARE(afterRenderedCount, 0);

            const auto afterPreview = view.previewCircles();
            const bool previewVisible = c.phase == RunPhase::Stopped && c.frame == 0;
            QCOMPARE(afterPreview.isEmpty(), !previewVisible);
            QCOMPARE(afterPreview.size(), beforePreview.size());
            for (int i = 0; i < afterPreview.size(); ++i) {
                QVERIFY(near(afterPreview[i].center.x(), beforePreview[i].center.x()));
                QVERIFY(near(afterPreview[i].center.y(), beforePreview[i].center.y()));
                QVERIFY(near(afterPreview[i].radius, beforePreview[i].radius));
            }

            const qint64 bounded = std::clamp<qint64>(c.frame, 0, finalFrame);
            const bool complementaryPhase = ((bounded / framesPerSecond) % 2) == 1;
            const QColor expectedPoint = complementaryPhase ? Colors::complementaryColor(c.to)
                                                            : Colors::chosenColor(c.to);
            QCOMPARE(view.jelenpontColor(), expectedPoint);

            // Selecting the already selected swatch is a no-op while the popup stays open.
            const QImage afterPopupImage = view.grab().toImage();
            QTest::mouseClick(colorSwatch(popup, c.to), Qt::LeftButton);
            const QImage noopPopupImage = view.grab().toImage();
            QCOMPARE(noopPopupImage, afterPopupImage);
            QCOMPARE(view.simulationFrame(), beforeFrame);
            QCOMPARE(view.resolution(), beforeResolution);
            QCOMPARE(view.alternatingEnabled(), beforeAlternating);
            QVERIFY(popup->isVisible());

            // Inspect the scene without the popup so popup swatch changes cannot satisfy
            // the image difference: a fresh view configured with the new chosen color before
            // its first paint is the exact reference for the recolored surface.
            QTest::keyClick(popup, Qt::Key_Escape);
            QVERIFY(!popup->isVisible());
            const QImage afterSceneImage = view.grab().toImage();
            FixtureView reference;
            reference.resize(view.size());
            reference.setPhase(RunPhase::Stopped);
            reference.setSimulationFrame(0);
            reference.setResolution(c.resolution);
            reference.setAlternatingEnabled(true);
            reference.setAv(0.0);
            reference.setChosenColorIndex(c.to);
            reference.setSimulationFrame(c.frame);
            reference.setPhase(c.phase);
            reference.closeSourcePopup();
            const QImage referenceSceneImage = reference.grab().toImage();
            QCOMPARE(afterSceneImage, referenceSceneImage);
            QVERIFY(afterSceneImage != beforeSceneImage);
            const QPoint center(qRound(afterSceneImage.width() / 2.0), qRound(afterSceneImage.height() / 2.0));
            QCOMPARE(afterSceneImage.pixelColor(center), expectedPoint);

            if (c.frame > 0) {
                // Sample an actual rendered impulse shell pixel at a point above the source,
                // inside the t = 0 shell (centered at the origin for AV 0) and away from the point.
                const int shellOffset = std::min<int>(40, std::max<int>(12, int(c.frame / 2)));
                const QPoint shellPixel(center.x(), center.y() - shellOffset);
                const QColor beforeShell = beforeSceneImage.pixelColor(shellPixel);
                const QColor afterShell = afterSceneImage.pixelColor(shellPixel);
                const QColor referenceShell = referenceSceneImage.pixelColor(shellPixel);
                QVERIFY(colorDistance(beforeShell, background) > 5);
                QVERIFY(colorDistance(afterShell, background) > 5);
                QVERIFY(afterShell != beforeShell);
                QCOMPARE(afterShell, referenceShell);
            }
            if (c.phase == RunPhase::Running && c.frame == 0) {
                // Color selection keeps the preview hidden at running t = 0.
                QVERIFY(view.previewCircles().isEmpty());
                QCOMPARE(strongestPixelNear(afterSceneImage, previewTopPoint(view, 0.0), dpr, background),
                         background);
            }
            if (c.phase == RunPhase::Stopped && c.frame == 0) {
                // The visible t = 0 preview recolors immediately to the new chosen color.
                QVERIFY(!view.previewCircles().isEmpty());
                const QColor peak = strongestPixelNear(afterSceneImage, previewTopPoint(view, 0.0), dpr, background);
                const QColor expectedChosen = compositeOver(background, view.chosenColor(), 166.0 / 255.0);
                const QColor expectedComplementary =
                    compositeOver(background, view.complementaryColor(), 166.0 / 255.0);
                QVERIFY(colorDistance(peak, expectedChosen) < colorDistance(peak, expectedComplementary));
                QVERIFY(colorDistance(peak, expectedChosen) < colorDistance(peak, background));
            }
        }
    }
    void resolutionPopupLayoutAndAccessibility()
    {
        FixtureView view;
        view.resize(600, 480);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setResolution(2);
        auto *popup = view.findChild<QWidget *>("resolution-popup");
        auto *group = view.findChild<QWidget *>("resolution-group");
        auto *current = view.findChild<QLabel *>("resolution-current");
        auto *currentLabel = view.findChild<QLabel *>("resolution-current-label");
        auto *title = view.findChild<QLabel *>("resolution-title");
        auto *helper = view.findChild<QLabel *>("resolution-helper");
        auto *close = view.findChild<QToolButton *>("resolution-close");
        QVERIFY(popup && group && current && currentLabel && title && helper && close);
        QVERIFY(!popup->isVisible());

        QTest::mouseClick(&view, Qt::RightButton, {}, {520, 120});
        QVERIFY(popup->isVisible());
        QCOMPARE(popup->size(), QSize(244, 136));
        QCOMPARE(popup->minimumSize(), QSize(244, 136));
        QCOMPARE(popup->maximumSize(), QSize(244, 136));
        QCOMPARE(title->text(), QString::fromUtf8("Felbontás"));
        QCOMPARE(currentLabel->text(), QString::fromUtf8("Jelenlegi szint"));
        QCOMPARE(helper->text(), QString::fromUtf8("1 = alapértelmezés (nem választható)"));
        QCOMPARE(helper->geometry(), QRect(12, 110, 220, 12));
        QCOMPARE(close->geometry(), QRect(208, 12, 24, 24));
        QCOMPARE(close->accessibleName(), QStringLiteral("Close"));
        QCOMPARE(close->cursor().shape(), Qt::PointingHandCursor);
        QCOMPARE(group->geometry(), QRect(12, 70, 220, 32));
        QCOMPARE(group->accessibleName(), QStringLiteral("Resolution"));
        auto *groupInterface = QAccessible::queryAccessibleInterface(group);
        QVERIFY(groupInterface);
        QCOMPARE(groupInterface->role(), QAccessible::Grouping);
        QCOMPARE(groupInterface->text(QAccessible::Name), QStringLiteral("Resolution"));
        QCOMPARE(popup->cursor().shape(), Qt::ArrowCursor);
        QCOMPARE(group->cursor().shape(), Qt::ArrowCursor);
        QCOMPARE(current->cursor().shape(), Qt::ArrowCursor);
        QCOMPARE(current->accessibleName(), QStringLiteral("Current resolution level"));
        QCOMPARE(current->focusPolicy(), Qt::NoFocus);
        QVERIFY(!current->hasFocus());
        QCOMPARE(current->geometry().right() + 1, 232);
        QCOMPARE(current->geometry().top(), 44);
        QCOMPARE(current->geometry().height(), 18);
        QVERIFY(popup->findChildren<QSlider *>().isEmpty());
        QVERIFY(popup->findChildren<QLineEdit *>().isEmpty());
        QCOMPARE(group->findChildren<QAbstractButton *>().size(), 3);
        QVERIFY(!popup->findChild<QAbstractButton *>("resolution-1"));
        QVERIFY(!resolutionSegment(popup, 1));

        const int levels[]{2, 5, 10};
        const int expectedX[]{12, 87, 162};
        for (int i = 0; i < 3; ++i) {
            auto *segment = resolutionSegment(popup, levels[i]);
            QVERIFY(segment);
            QCOMPARE(segment->parentWidget(), group);
            const QRect geometry(segment->mapTo(popup, QPoint(0, 0)), segment->size());
            QCOMPARE(geometry, QRect(expectedX[i], 70, 70, 32));
            QCOMPARE(segment->accessibleName(), QStringLiteral("Resolution %1").arg(levels[i]));
            QCOMPARE(segment->accessibleDescription(),
                     QStringLiteral("Shells per simulation time unit: %1").arg(levels[i]));
            QVERIFY(segment->isCheckable());
            QVERIFY(segment->autoExclusive());
            QVERIFY(segment->isEnabled());
            QCOMPARE(segment->cursor().shape(), Qt::PointingHandCursor);
            QCOMPARE(segment->isChecked(), levels[i] == 2);
            auto *segmentInterface = QAccessible::queryAccessibleInterface(segment);
            QVERIFY(segmentInterface);
            QCOMPARE(segmentInterface->role(), QAccessible::RadioButton);
            QCOMPARE(segmentInterface->text(QAccessible::Name),
                     QStringLiteral("Resolution %1").arg(levels[i]));
            QVERIFY(segmentInterface->state().checkable);
            QCOMPARE(bool(segmentInterface->state().checked), levels[i] == 2);
        }

        const auto whitePixels = [&](const QRect &logicalRect) {
            const QImage image = popup->grab().toImage();
            const double scale = image.devicePixelRatio();
            const QRect physical(qRound(logicalRect.x() * scale), qRound(logicalRect.y() * scale),
                                 qRound(logicalRect.width() * scale),
                                 qRound(logicalRect.height() * scale));
            const QRect clipped = physical.intersected(image.rect());
            int count = 0;
            for (int y = clipped.top(); y <= clipped.bottom(); ++y) {
                for (int x = clipped.left(); x <= clipped.right(); ++x) {
                    const QColor color = image.pixelColor(x, y);
                    if (color.red() >= 254 && color.green() >= 254 && color.blue() >= 254)
                        ++count;
                }
            }
            return count;
        };
        const auto segmentRect = [&](int level) {
            auto *segment = resolutionSegment(popup, level);
            return QRect(segment->mapTo(popup, QPoint(0, 0)), segment->size());
        };
        QCOMPARE(current->text(), QStringLiteral("2"));
        QCOMPARE(current->accessibleDescription(), QStringLiteral("2"));
        QVERIFY(whitePixels(segmentRect(2)) > 20);
        QCOMPARE(whitePixels(segmentRect(5)), 0);
        QCOMPARE(whitePixels(segmentRect(10)), 0);

        view.setResolution(1);
        QCOMPARE(current->text(), QString::fromUtf8("1 (alapértelmezés)"));
        QCOMPARE(current->accessibleDescription(),
                 QStringLiteral("1, baseline fallback, not selectable"));
        for (int level : levels) {
            QCOMPARE(resolutionSegment(popup, level)->isChecked(), false);
            QCOMPARE(whitePixels(segmentRect(level)), 0);
            QVERIFY(resolutionSegment(popup, level)->isEnabled());
        }

        view.setResolution(5);
        QCOMPARE(current->text(), QStringLiteral("5"));
        QCOMPARE(current->accessibleDescription(), QStringLiteral("5"));
        QVERIFY(resolutionSegment(popup, 5)->isChecked());
        QVERIFY(!resolutionSegment(popup, 2)->isChecked());
        QVERIFY(!resolutionSegment(popup, 10)->isChecked());
        QVERIFY(whitePixels(segmentRect(5)) > 20);
        QCOMPARE(whitePixels(segmentRect(2)), 0);
        QCOMPARE(whitePixels(segmentRect(10)), 0);

        view.setResolution(10);
        QCOMPARE(current->text(), QStringLiteral("10"));
        QVERIFY(resolutionSegment(popup, 10)->isChecked());
        QVERIFY(!resolutionSegment(popup, 2)->isChecked());
        QVERIFY(!resolutionSegment(popup, 5)->isChecked());
        QVERIFY(whitePixels(segmentRect(10)) > 20);
        QCOMPARE(whitePixels(segmentRect(2)), 0);
        QCOMPARE(whitePixels(segmentRect(5)), 0);
    }
    void resolutionPopupRightClickPlacement()
    {
        FixtureView view;
        view.resize(700, 520);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setResolution(2);
        view.setChosenColorIndex(3);
        view.setAlternatingEnabled(true);
        view.setSimulationFrame(90);
        view.setPhase(RunPhase::Paused);
        auto *resolution = view.findChild<QWidget *>("resolution-popup");
        auto *source = view.findChild<QWidget *>("source-popup");
        QVERIFY(resolution && source && !resolution->isVisible() && !source->isVisible());
        const auto beforeFrame = *view.frame();
        const auto beforePreview = view.previewCircles();
        const QColor expectedPhaseColor = ((std::clamp<qint64>(90, 0, finalFrame) / framesPerSecond) % 2 == 0)
                                              ? view.chosenColor()
                                              : view.complementaryColor();
        QCOMPARE(view.jelenpontColor(), expectedPhaseColor);
        const QImage before = view.grab().toImage();

        const QPoint anchor(350, 260); // over the source hit target
        QTest::mouseClick(&view, Qt::RightButton, {}, anchor);
        QVERIFY(resolution->isVisible());
        QVERIFY(!source->isVisible());
        QCOMPARE(view.resolution(), 2);
        QCOMPARE(view.phase(), RunPhase::Paused);
        QCOMPARE(view.simulationFrame(), qint64(90));
        QCOMPARE(view.av(), 0.0);
        QCOMPARE(view.chosenColorIndex(), 3);
        QCOMPARE(view.jelenpontColor(), expectedPhaseColor);
        QCOMPARE(view.frame()->worldToView, beforeFrame.worldToView);
        QCOMPARE(view.frame()->projection, beforeFrame.projection);
        QCOMPARE(view.frame()->pointPositionWorld, beforeFrame.pointPositionWorld);
        QCOMPARE(view.previewCircles().size(), beforePreview.size());
        QCOMPARE(resolution->pos(), QPoint(anchor.x() - 122, anchor.y() - 12 - 136));

        const QPoint opened = resolution->pos();
        QTest::mouseClick(&view, Qt::RightButton, {}, {100, 100});
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), opened);
        QCOMPARE(view.resolution(), 2);
        QTest::mouseClick(&view, Qt::RightButton, {}, {350, 450});
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), opened);
        QCOMPARE(view.frame()->worldToView, beforeFrame.worldToView);

        // Right-clicks on the popup surface and control-like child widgets are ignored.
        QTest::mouseClick(resolution, Qt::RightButton, {}, {80, 50});
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), opened);
        QCOMPARE(view.resolution(), 2);
        auto *segment2 = resolutionSegment(resolution, 2);
        auto *segment5 = resolutionSegment(resolution, 5);
        QTest::mouseClick(segment5, Qt::RightButton);
        QCOMPARE(view.resolution(), 2);
        QVERIFY(!segment5->isChecked());
        QVERIFY(segment2->isChecked());
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), opened);

        QTest::keyClick(resolution, Qt::Key_Escape);
        QVERIFY(!resolution->isVisible());
        QCOMPARE(view.grab().toImage(), before);

        // Below placement when there is no room above.
        QTest::mouseClick(&view, Qt::RightButton, {}, {400, 40});
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), QPoint(400 - 122, 40 + 12));
        QTest::keyClick(resolution, Qt::Key_Escape);

        // Clamped inside the 8 px inset near the right edge.
        QTest::mouseClick(&view, Qt::RightButton, {}, {690, 200});
        QVERIFY(resolution->isVisible());
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(resolution->geometry()));
        QCOMPARE(resolution->x() + resolution->width(), view.width() - 8);
        QTest::keyClick(resolution, Qt::Key_Escape);
    }
    void resolutionPopupSelectionPreservesState()
    {
        constexpr int chosenIndex = 4;
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        QVERIFY(chosen != complementary);

        struct StateCase
        {
            RunPhase phase;
            qint64 frame;
        };
        const StateCase states[]{
            {RunPhase::Stopped, 0},
            {RunPhase::Running, 119},
            {RunPhase::Paused, 59},
            {RunPhase::Held, 600},
        };
        const int levels[]{2, 5, 10};
        const double av = 2.5;

        for (const StateCase &state : states) {
            for (bool complementaryDisplay : {false, true}) {
                FixtureView view;
                view.resize(500, 400);
                view.show();
                QVERIFY(QTest::qWaitForWindowExposed(&view));
                view.setChosenColorIndex(chosenIndex);
                view.setAv(av);
                view.setAlternatingEnabled(true);
                view.setComplementaryDisplayEnabled(complementaryDisplay);
                view.setSimulationFrame(state.frame);
                view.setPhase(state.phase);
                view.setResolution(1);

                const qint64 boundedFrame = std::clamp<qint64>(state.frame, 0, finalFrame);
                const bool complementaryPhase = ((boundedFrame / framesPerSecond) % 2) == 1;
                const QColor expectedPhaseColor = complementaryPhase ? complementary : chosen;
                const auto initialPreview = view.previewCircles();
                const auto initialState = *view.frame();

                QTest::mouseClick(&view, Qt::RightButton, {}, {470, 100});
                auto *popup = view.findChild<QWidget *>("resolution-popup");
                auto *current = view.findChild<QLabel *>("resolution-current");
                QVERIFY(popup && current && popup->isVisible());
                const QPoint opened = popup->pos();

                for (int level : levels) {
                    auto *segment = resolutionSegment(popup, level);
                    QVERIFY(segment);
                    QTest::mouseClick(segment, Qt::LeftButton);
                    QCOMPARE(view.resolution(), level);
                    QCOMPARE(current->text(), QString::number(level));
                    QCOMPARE(current->accessibleDescription(), QString::number(level));
                    QVERIFY(segment->isChecked());
                    for (int other : levels)
                        QCOMPARE(resolutionSegment(popup, other)->isChecked(), other == level);
                    QVERIFY(popup->isVisible());
                    QCOMPARE(popup->pos(), opened);

                    QCOMPARE(view.phase(), state.phase);
                    QCOMPARE(view.simulationFrame(), state.frame);
                    QCOMPARE(view.av(), av);
                    QCOMPARE(view.chosenColorIndex(), chosenIndex);
                    QCOMPARE(view.chosenColor(), chosen);
                    QCOMPARE(view.complementaryColor(), complementary);
                    QCOMPARE(view.jelenpontColor(), expectedPhaseColor);
                    const auto currentFrame = *view.frame();
                    QCOMPARE(currentFrame.worldToView, initialState.worldToView);
                    QCOMPARE(currentFrame.projection, initialState.projection);
                    QCOMPARE(currentFrame.pointPositionWorld, initialState.pointPositionWorld);
                    QCOMPARE(currentFrame.lightPositionWorld, initialState.lightPositionWorld);
                    QCOMPARE(currentFrame.background, initialState.background);
                    const auto preview = view.previewCircles();
                    QCOMPARE(preview.size(), initialPreview.size());
                    for (int i = 0; i < preview.size(); ++i) {
                        QVERIFY(near(preview[i].center.x(), initialPreview[i].center.x()));
                        QVERIFY(near(preview[i].center.y(), initialPreview[i].center.y()));
                        QVERIFY(near(preview[i].radius, initialPreview[i].radius));
                    }

                    const auto geometry = simulationGeometry(state.frame, av, level);
                    if (state.frame == 0) {
                        QVERIFY(geometry.waves.empty());
                    } else {
                        QVERIFY(!geometry.waves.empty());
                        for (const auto &wave : geometry.waves) {
                            QCOMPARE(wave.resolution, level);
                            QVERIFY(wave.radius > 0.0);
                            QVERIFY(near(wave.radius, state.frame / double(framesPerSecond) -
                                                          double(wave.emission) / level));
                        }
                    }
                    int renderedCount = 0;
                    for (const auto &wave : geometry.waves) {
                        const ImpulseRendering rendering =
                            impulseRendering(wave, true, chosenIndex, complementaryDisplay);
                        if (rendering.rendered) {
                            ++renderedCount;
                            QCOMPARE(rendering.color,
                                     complementaryDisplay
                                         ? (((wave.emission / level) % 2 == 0) ? chosen : complementary)
                                         : chosen);
                        }
                    }
                    if (state.frame == 600) {
                        QCOMPARE(int(geometry.waves.size()), 10 * level);
                        QCOMPARE(renderedCount, complementaryDisplay ? 10 * level : 5 * (level + 1));
                        QCOMPARE(view.phase(), RunPhase::Held);
                        QVERIFY(view.previewCircles().isEmpty());
                    } else if (state.frame == 0) {
                        QCOMPARE(renderedCount, 0);
                    } else {
                        QVERIFY(renderedCount > 0);
                    }

                    // Selecting the current level is a no-op.
                    QTest::mouseClick(segment, Qt::LeftButton);
                    QCOMPARE(view.resolution(), level);
                    QVERIFY(popup->isVisible());
                    QCOMPARE(popup->pos(), opened);

                    QTest::keyClick(popup, Qt::Key_Escape);
                    QVERIFY(!popup->isVisible());
                    FixtureView reference;
                    reference.resize(view.size());
                    reference.setChosenColorIndex(chosenIndex);
                    reference.setAv(av);
                    reference.setAlternatingEnabled(true);
                    reference.setComplementaryDisplayEnabled(complementaryDisplay);
                    reference.setResolution(level);
                    reference.setSimulationFrame(state.frame);
                    reference.setPhase(state.phase);
                    reference.closeSourcePopup();
                    QCOMPARE(view.grab().toImage(), reference.grab().toImage());
                    QCOMPARE(view.resolution(), level);

                    QTest::mouseClick(&view, Qt::RightButton, {}, {470, 100});
                    QVERIFY(popup->isVisible());
                    QCOMPARE(current->text(), QString::number(level));
                }
            }
        }
    }
    void resolutionPopupKeyboardAndDismissal()
    {
        FixtureView view;
        view.resize(600, 480);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setResolution(2);
        auto *popup = view.findChild<QWidget *>("resolution-popup");
        auto *close = view.findChild<QToolButton *>("resolution-close");
        auto *current = view.findChild<QLabel *>("resolution-current");
        QVERIFY(popup && close && current);
        QTest::mouseClick(&view, Qt::RightButton, {}, {550, 100});
        QVERIFY(popup->isVisible());
        auto *seg2 = resolutionSegment(popup, 2);
        auto *seg5 = resolutionSegment(popup, 5);
        auto *seg10 = resolutionSegment(popup, 10);
        QVERIFY(seg2 && seg5 && seg10);
        QVERIFY(!seg2->hasFocus());
        QVERIFY(!seg5->hasFocus());
        QVERIFY(!close->hasFocus());

        const auto hasFocusRing = [&](QAbstractButton *segment) {
            const QImage image = popup->grab().toImage();
            const double scale = image.devicePixelRatio();
            const QRect geometry(segment->mapTo(popup, QPoint(0, 0)), segment->size());
            const QPoint logical(geometry.x() + geometry.width() / 2, geometry.y() - 2);
            const QColor color = image.pixelColor(qRound(logical.x() * scale),
                                                  qRound(logical.y() * scale));
            return color.red() < 140 && color.green() > 160 && color.blue() > 160;
        };

        close->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(close->hasFocus());
        QTest::keyClick(close, Qt::Key_Tab);
        QTRY_VERIFY(seg2->hasFocus());
        QVERIFY(hasFocusRing(seg2));
        QTest::keyClick(seg2, Qt::Key_Tab);
        QTRY_VERIFY(close->hasFocus());
        QTest::keyClick(close, Qt::Key_Backtab);
        QTRY_VERIFY(seg2->hasFocus());
        QTest::keyClick(seg2, Qt::Key_Backtab);
        QTRY_VERIFY(close->hasFocus());
        QTest::keyClick(close, Qt::Key_Tab);
        QTRY_VERIFY(seg2->hasFocus());

        QTest::keyClick(seg2, Qt::Key_Right);
        QCOMPARE(view.resolution(), 5);
        QCOMPARE(current->text(), QStringLiteral("5"));
        QTRY_VERIFY(seg5->hasFocus());
        QVERIFY(seg5->isChecked());
        QVERIFY(!seg2->isChecked());
        QVERIFY(hasFocusRing(seg5));

        QTest::keyClick(seg5, Qt::Key_Left);
        QCOMPARE(view.resolution(), 2);
        QTRY_VERIFY(seg2->hasFocus());
        QTest::keyClick(seg2, Qt::Key_Left);
        QCOMPARE(view.resolution(), 10);
        QTRY_VERIFY(seg10->hasFocus());
        QTest::keyClick(seg10, Qt::Key_Right);
        QCOMPARE(view.resolution(), 2);
        QTRY_VERIFY(seg2->hasFocus());
        QTest::keyClick(seg2, Qt::Key_End);
        QCOMPARE(view.resolution(), 10);
        QTRY_VERIFY(seg10->hasFocus());
        QTest::keyClick(seg10, Qt::Key_Home);
        QCOMPARE(view.resolution(), 2);
        QTRY_VERIFY(seg2->hasFocus());
        QTest::keyClick(seg2, Qt::Key_Down);
        QCOMPARE(view.resolution(), 2);
        QTRY_VERIFY(seg2->hasFocus());

        view.setResolution(2);
        seg5->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(seg5->hasFocus());
        QVERIFY(!seg5->isChecked());
        QTest::keyClick(seg5, Qt::Key_Space);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(seg5->isChecked());
        QCOMPARE(current->text(), QStringLiteral("5"));
        QTRY_VERIFY(seg5->hasFocus());
        seg10->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(seg10->hasFocus());
        QTest::keyClick(seg10, Qt::Key_Return);
        QCOMPARE(view.resolution(), 10);
        QVERIFY(seg10->isChecked());
        QTest::keyClick(seg10, Qt::Key_Enter);
        QCOMPARE(view.resolution(), 10);
        QVERIFY(popup->isVisible());

        QTest::keyClick(seg10, Qt::Key_Escape);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 10);
        QTRY_VERIFY(view.hasFocus());

        QTest::mouseClick(&view, Qt::RightButton, {}, {550, 100});
        QVERIFY(popup->isVisible());
        QCOMPARE(current->text(), QStringLiteral("10"));
        QVERIFY(seg10->isChecked());
        QTest::mouseClick(close, Qt::LeftButton);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 10);

        QTest::mouseClick(&view, Qt::RightButton, {}, {550, 100});
        QVERIFY(popup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, {10, 10});
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 10);

        view.setResolution(1);
        QTest::mouseClick(&view, Qt::RightButton, {}, {550, 100});
        QVERIFY(popup->isVisible());
        QCOMPARE(current->text(), QString::fromUtf8("1 (alapértelmezés)"));
        QVERIFY(!seg2->isChecked() && !seg5->isChecked() && !seg10->isChecked());
        close->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(close->hasFocus());
        QTest::keyClick(close, Qt::Key_Tab);
        QTRY_VERIFY(seg2->hasFocus());
        QTest::keyClick(seg2, Qt::Key_Home);
        QCOMPARE(view.resolution(), 2);
        QVERIFY(seg2->isChecked());
        QCOMPARE(current->text(), QStringLiteral("2"));
        QTest::keyClick(seg2, Qt::Key_Right);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(seg5->isChecked());
        QCOMPARE(current->text(), QStringLiteral("5"));
        QTest::keyClick(seg5, Qt::Key_Escape);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 5);
    }
    void resolutionPopupSessionRetentionAndConfig()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString configPath = directory.filePath("config.toml");
        QByteArray configured("resolution = 5\nframe_handling = \"drop\"\n");
        {
            QFile config(configPath);
            QVERIFY(config.open(QIODevice::WriteOnly | QIODevice::Truncate));
            QCOMPARE(config.write(configured), configured.size());
        }
        QCOMPARE(readResolution(configPath), 5);

        FixtureView view;
        view.resize(640, 480);
        const QByteArray configBytes = readConfigBytes(configPath, nullptr);
        auto clockOwner = EmissionClock::open(
            view, std::string_view(configBytes.constData(), static_cast<std::size_t>(configBytes.size())));
        QVERIFY(clockOwner);
        EmissionClock &clock = *clockOwner;
        RunControls controls(view, clock);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setResolution(readResolution(configPath));
        QCOMPARE(view.resolution(), 5);
        auto *popup = view.findChild<QWidget *>("resolution-popup");
        auto *current = view.findChild<QLabel *>("resolution-current");
        auto *play = controls.findChild<QToolButton *>("play");
        auto *stop = controls.findChild<QToolButton *>("stop");
        QVERIFY(popup && current && play && stop);

        const auto openAt = [&] { QTest::mouseClick(&view, Qt::RightButton, {}, {560, 100}); };

        openAt();
        QVERIFY(popup->isVisible());
        QCOMPARE(current->text(), QStringLiteral("5"));
        QTest::mouseClick(resolutionSegment(popup, 10), Qt::LeftButton);
        QCOMPARE(view.resolution(), 10);
        QVERIFY(popup->isVisible());
        {
            QFile config(configPath);
            QVERIFY(config.open(QIODevice::ReadOnly));
            QCOMPARE(config.readAll(), configured);
        }
        QCOMPARE(readResolution(configPath), 5);
        FixtureView fresh;
        fresh.setResolution(readResolution(configPath));
        QCOMPARE(fresh.resolution(), 5);
        auto *freshPopup = fresh.findChild<QWidget *>("resolution-popup");
        auto *freshCurrent = fresh.findChild<QLabel *>("resolution-current");
        QVERIFY(freshPopup && freshCurrent);
        QCOMPARE(freshCurrent->text(), QStringLiteral("5"));
        QVERIFY(resolutionSegment(freshPopup, 5)->isChecked());

        // Control-bar clicks close the popup while retaining the selected level.
        QTest::mouseClick(play, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 10);
        QCOMPARE(view.simulationFrame(), qint64(0));

        openAt();
        QVERIFY(popup->isVisible());
        QTest::mouseClick(resolutionSegment(popup, 5), Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(popup->isVisible());
        QTest::mouseClick(play, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Paused);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 5);

        openAt();
        QVERIFY(popup->isVisible());
        QTest::mouseClick(resolutionSegment(popup, 2), Qt::LeftButton);
        QCOMPARE(view.resolution(), 2);
        QTest::mouseClick(play, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Running);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 2);

        openAt();
        QVERIFY(popup->isVisible());
        QTest::mouseClick(resolutionSegment(popup, 10), Qt::LeftButton);
        QCOMPARE(view.resolution(), 10);
        QTest::mouseClick(stop, Qt::LeftButton);
        QCOMPARE(clock.phase(), RunPhase::Stopped);
        QVERIFY(!popup->isVisible());
        QCOMPARE(view.resolution(), 10);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QVERIFY(!view.previewCircles().isEmpty());

        // The automatic held endpoint leaves an open popup open and active.
        {
            FixtureView heldView;
            heldView.resize(640, 480);
            heldView.show();
            QVERIFY(QTest::qWaitForWindowExposed(&heldView));
            heldView.setResolution(5);
            heldView.setPhase(RunPhase::Running);
            heldView.setSimulationFrame(590);
            auto *heldPopup = heldView.findChild<QWidget *>("resolution-popup");
            auto *heldCurrent = heldView.findChild<QLabel *>("resolution-current");
            QVERIFY(heldPopup && heldCurrent);
            QTest::mouseClick(&heldView, Qt::RightButton, {}, {560, 100});
            QVERIFY(heldPopup->isVisible());
            heldView.setSimulationFrame(600);
            heldView.setPhase(RunPhase::Held);
            QVERIFY(heldPopup->isVisible());
            const QPoint heldPosition = heldPopup->pos();
            QTest::mouseClick(resolutionSegment(heldPopup, 5), Qt::LeftButton);
            QCOMPARE(heldView.resolution(), 5);
            QCOMPARE(heldView.phase(), RunPhase::Held);
            QCOMPARE(heldView.simulationFrame(), qint64(600));
            QVERIFY(heldView.previewCircles().isEmpty());
            QVERIFY(heldPopup->isVisible());
            QCOMPARE(heldPopup->pos(), heldPosition);

            // A new run and Stop close the popup and retain the session level.
            heldView.setPhase(RunPhase::Running);
            QVERIFY(!heldPopup->isVisible());
            QCOMPARE(heldView.resolution(), 5);
            heldView.setPhase(RunPhase::Held);
            heldView.setSimulationFrame(600);
            QTest::mouseClick(&heldView, Qt::RightButton, {}, {560, 100});
            QVERIFY(heldPopup->isVisible());
            QTest::mouseClick(resolutionSegment(heldPopup, 2), Qt::LeftButton);
            QCOMPARE(heldView.resolution(), 2);
            heldView.setPhase(RunPhase::Stopped);
            QVERIFY(!heldPopup->isVisible());
            QCOMPARE(heldView.resolution(), 2);
            QTest::mouseClick(&heldView, Qt::RightButton, {}, {560, 100});
            QVERIFY(heldPopup->isVisible());
            QCOMPARE(heldCurrent->text(), QStringLiteral("2"));
            QVERIFY(resolutionSegment(heldPopup, 2)->isChecked());
            QTest::keyClick(heldPopup, Qt::Key_Escape);
            QVERIFY(!heldPopup->isVisible());
            QCOMPARE(heldView.resolution(), 2);
        }

        // A new run closes the resolution popup even without phaseChanged wiring.
        FixtureView runView;
        runView.resize(640, 480);
        auto runClockOwner = EmissionClock::open(runView, clockConfig(FrameHandling::Drop));
        QVERIFY(runClockOwner);
        EmissionClock &runClock = *runClockOwner;
        runView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&runView));
        runView.setResolution(2);
        auto *runPopup = runView.findChild<QWidget *>("resolution-popup");
        QVERIFY(runPopup);
        QTest::mouseClick(&runView, Qt::RightButton, {}, {560, 100});
        QVERIFY(runPopup->isVisible());
        runClock.toggle();
        QCOMPARE(runClock.phase(), RunPhase::Running);
        QVERIFY(!runPopup->isVisible());
        QCOMPARE(runView.resolution(), 2);
        runClock.stop();
    }
    void resolutionPopupCoexistence()
    {
        FixtureView view;
        view.resize(700, 520);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setResolution(2);
        const QPoint sourcePoint = projectLogical(view, QVector3D()).toPoint();
        auto *source = view.findChild<QWidget *>("source-popup");
        auto *resolution = view.findChild<QWidget *>("resolution-popup");
        auto *field = view.findChild<QLineEdit *>("av-field");
        auto *sourceClose = view.findChild<QToolButton *>("source-close");
        auto *resolutionClose = view.findChild<QToolButton *>("resolution-close");
        QVERIFY(source && resolution && field && sourceClose && resolutionClose);

        QTest::mouseClick(&view, Qt::LeftButton, {}, sourcePoint);
        QVERIFY(source->isVisible());
        QVERIFY(!resolution->isVisible());
        const QPoint sourceOpened = source->pos();
        const QString sourceInitialField = field->text();

        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 460});
        QVERIFY(resolution->isVisible());
        QVERIFY(source->isVisible());
        QCOMPARE(source->pos(), sourceOpened);
        QCOMPARE(field->text(), sourceInitialField);
        const QPoint resolutionOpened = resolution->pos();

        QTest::mouseClick(resolutionSegment(resolution, 5), Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(source->isVisible());
        QCOMPARE(source->pos(), sourceOpened);
        QCOMPARE(view.av(), 0.0);
        QCOMPARE(view.chosenColorIndex(), 0);
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), resolutionOpened);

        QTest::mouseClick(colorSwatch(source, 6), Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 6);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), resolutionOpened);
        QVERIFY(source->isVisible());
        QCOMPARE(source->pos(), sourceOpened);

        // Tab continues across both open popups in z-order with each popup's own order.
        field->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(field->hasFocus());
        QTest::keyClick(field, Qt::Key_Tab);
        QTRY_VERIFY(resolutionClose->hasFocus());
        auto *resSeg5 = resolutionSegment(resolution, 5);
        auto *resSeg2 = resolutionSegment(resolution, 2);
        QVERIFY(resSeg5 && resSeg2);
        QTest::keyClick(resolutionClose, Qt::Key_Tab);
        QTRY_VERIFY(resSeg5->hasFocus());
        QTest::keyClick(resSeg5, Qt::Key_Tab);
        QTRY_VERIFY(sourceClose->hasFocus());

        field->setFocus(Qt::OtherFocusReason);
        field->setText("1.5");
        QTRY_VERIFY(field->hasFocus());
        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 460});
        QVERIFY(field->hasFocus());
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), resolutionOpened);
        QCOMPARE(view.av(), 0.0);
        field->setText("0.75");

        // Escape in the focused source popup closes only the source popup.
        QTest::keyClick(field, Qt::Key_Escape);
        QVERIFY(!source->isVisible());
        QVERIFY(resolution->isVisible());
        QCOMPARE(view.resolution(), 5);
        QCOMPARE(view.av(), 0.0);
        QTRY_VERIFY(resolutionClose->hasFocus());
        QTest::mouseClick(&view, Qt::LeftButton, {}, sourcePoint);
        QVERIFY(source->isVisible());
        QCOMPARE(field->text(), QStringLiteral("0"));
        QCOMPARE(view.resolution(), 5);
        QVERIFY(field->hasFocus() || resolutionClose->hasFocus() || sourceClose->hasFocus() ||
                QApplication::focusWidget() == source);

        // Right-click on the source-preview field opens no context menu and changes nothing.
        field->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(field->hasFocus());
        QTest::mouseClick(field, Qt::RightButton);
        QVERIFY(QApplication::activePopupWidget() == nullptr);
        QContextMenuEvent contextMenu(QContextMenuEvent::Mouse, QPoint(5, 5),
                                      field->mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(field, &contextMenu);
        QVERIFY(QApplication::activePopupWidget() == nullptr);
        QCOMPARE(field->text(), QStringLiteral("0"));
        QCOMPARE(view.av(), 0.0);
        QVERIFY(source->isVisible() && resolution->isVisible());

        // Escape in the focused resolution popup closes only the resolution popup.
        auto *seg2 = resolutionSegment(resolution, 2);
        QVERIFY(seg2);
        seg2->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(seg2->hasFocus());
        QTest::keyClick(seg2, Qt::Key_Escape);
        QVERIFY(!resolution->isVisible());
        QVERIFY(source->isVisible());
        QCOMPARE(view.resolution(), 5);
        QTRY_VERIFY(sourceClose->hasFocus());

        // Clicking the visible source hit target keeps the resolution popup open
        // and raises the source popup to the top.
        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 460});
        QVERIFY(resolution->isVisible());
        const QPoint resolutionSecond = resolution->pos();
        QTest::mouseClick(&view, Qt::LeftButton, {}, sourcePoint);
        QVERIFY(source->isVisible());
        QVERIFY(resolution->isVisible());
        QCOMPARE(resolution->pos(), resolutionSecond);
        QCOMPARE(view.resolution(), 5);

        // Escape with no popup focus closes the last-interacted popup first (the raised source).
        view.setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(view.hasFocus());
        QTest::keyClick(&view, Qt::Key_Escape);
        QVERIFY(!source->isVisible());
        QVERIFY(resolution->isVisible());
        QTest::keyClick(&view, Qt::Key_Escape);
        QVERIFY(!resolution->isVisible());
        QCOMPARE(view.resolution(), 5);
        QTRY_VERIFY(view.hasFocus());

        // Clicking inside one popup never counts as an outside click for the other,
        // and raising works when the panels overlap.
        QTest::mouseClick(&view, Qt::LeftButton, {}, sourcePoint);
        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 460});
        QVERIFY(source->isVisible() && resolution->isVisible());
        source->move(200, 100);
        resolution->move(300, 200);
        QCoreApplication::processEvents();
        const QPoint overlap(350, 230);
        const auto within = [](QWidget *child, QWidget *popup) {
            return child && (child == popup || popup->isAncestorOf(child));
        };
        QVERIFY(within(QApplication::widgetAt(view.mapToGlobal(overlap)), resolution));
        QTest::mouseClick(source, Qt::LeftButton, {}, {10, 20});
        QVERIFY(source->isVisible() && resolution->isVisible());
        QVERIFY(within(QApplication::widgetAt(view.mapToGlobal(overlap)), source));
        QTest::mouseClick(resolution, Qt::LeftButton, {}, {235, 130});
        QVERIFY(source->isVisible() && resolution->isVisible());
        QVERIFY(within(QApplication::widgetAt(view.mapToGlobal(overlap)), resolution));

        QTest::mouseClick(resolutionClose, Qt::LeftButton);
        QVERIFY(!resolution->isVisible());
        QVERIFY(source->isVisible());
        QCOMPARE(view.resolution(), 5);
        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 460});
        QVERIFY(resolution->isVisible());
        QTest::mouseClick(sourceClose, Qt::LeftButton);
        QVERIFY(!source->isVisible());
        QVERIFY(resolution->isVisible());
        QCOMPARE(view.resolution(), 5);

        // Outside click closes both without swallowing the orbit gesture.
        QTest::mouseClick(&view, Qt::LeftButton, {}, sourcePoint);
        QVERIFY(source->isVisible() && resolution->isVisible());
        const auto beforeOrbit = *view.frame();
        QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
        QVERIFY(!source->isVisible() && !resolution->isVisible());
        QTest::mouseMove(&view, {90, 55});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {90, 55});
        QVERIFY(view.frame()->worldToView != beforeOrbit.worldToView);
        QCOMPARE(view.resolution(), 5);
    }
    void resolutionPopupControlsAndMinimumView()
    {
        for (bool fromLarger : {false, true}) {
            FixtureView view;
            view.setMinimumSize(SpaceView::minimumPreviewViewSize());
            view.resize(fromLarger ? QSize(640, 600) : QSize(1, 1));
            auto clockOwner = EmissionClock::open(view, clockConfig(FrameHandling::Drop));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            const QSize viewSize = fromLarger ? QSize(640, 600) : SpaceView::minimumPreviewViewSize();
            if (fromLarger) {
                view.resize(viewSize);
                QCoreApplication::processEvents();
            } else {
                QCOMPARE(view.size(), viewSize);
            }
            view.setResolution(2);
            auto *resolution = view.findChild<QWidget *>("resolution-popup");
            auto *source = view.findChild<QWidget *>("source-popup");
            auto *play = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            QVERIFY(resolution && source && play && stop);

            const QPoint anchor = fromLarger ? QPoint(600, 520) : QPoint(view.width() / 2, 300);
            QTest::mouseClick(&view, Qt::RightButton, {}, anchor);
            QVERIFY(resolution->isVisible());
            if (fromLarger) {
                view.resize(SpaceView::minimumPreviewViewSize());
                QCoreApplication::processEvents();
            }
            QCOMPARE(view.size(), SpaceView::minimumPreviewViewSize());
            QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(resolution->geometry()));
            QVERIFY(!resolution->geometry().intersects(controls.geometry()));
            for (auto *button : {play, stop}) {
                QCOMPARE(QApplication::widgetAt(button->mapToGlobal(button->rect().center())),
                         static_cast<QWidget *>(button));
            }
            const QPoint sourcePoint(view.width() / 2, view.height() / 2);
            QCOMPARE(QApplication::widgetAt(view.mapToGlobal(sourcePoint)), static_cast<QWidget *>(&view));

            const QPoint opened = resolution->pos();
            QTest::mouseClick(play, Qt::RightButton);
            QVERIFY(resolution->isVisible());
            QCOMPARE(resolution->pos(), opened);
            QCOMPARE(view.resolution(), 2);
            QTest::mouseClick(resolution, Qt::RightButton, {}, {10, 10});
            QVERIFY(resolution->isVisible());
            QCOMPARE(resolution->pos(), opened);

            if (!fromLarger) {
                QTest::mouseClick(play, Qt::LeftButton);
                QCOMPARE(clock.phase(), RunPhase::Running);
                QVERIFY(!resolution->isVisible());
                QCOMPARE(view.resolution(), 2);
                clock.stop();
            }

            // Source popup remains independent and resolution opens clear of both.
            QTest::mouseClick(&view, Qt::LeftButton, {}, sourcePoint);
            QVERIFY(source->isVisible());
            const QPoint sourceOpened = source->pos();
            QTest::mouseClick(&view, Qt::RightButton, {}, {view.width() / 2, 300});
            QVERIFY(resolution->isVisible());
            QCOMPARE(source->pos(), sourceOpened);
            QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(resolution->geometry()));
            QVERIFY(!resolution->geometry().intersects(controls.geometry()));
            QVERIFY(!resolution->geometry().intersects(source->geometry()));
            QTest::mouseClick(play, Qt::LeftButton);
            QVERIFY(!source->isVisible() && !resolution->isVisible());
            QCOMPARE(clock.phase(), RunPhase::Running);
            clock.stop();
        }
    }
    void resolutionPopupColorIndependence()
    {
        FixtureView view;
        view.resize(700, 520);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setAlternatingEnabled(true);
        view.setSimulationFrame(90); // complementary phase
        view.setChosenColorIndex(1);
        view.setResolution(2);
        QTest::mouseClick(&view, Qt::RightButton, {}, {620, 460});
        auto *popup = view.findChild<QWidget *>("resolution-popup");
        auto *current = view.findChild<QLabel *>("resolution-current");
        QVERIFY(popup && current && popup->isVisible());
        const QColor phaseColor = view.jelenpontColor();
        QCOMPARE(phaseColor, view.complementaryColor());
        const QImage chrome = popup->grab().toImage();

        const auto popupColor = [&](const QPoint &logical) {
            const QImage image = popup->grab().toImage();
            const double scale = image.devicePixelRatio();
            return image.pixelColor(qRound(logical.x() * scale), qRound(logical.y() * scale));
        };
        QCOMPARE(popupColor({20, 128}), QColor(0x17, 0x1D, 0x2D));
        QCOMPARE(popupColor({167, 86}), QColor(0x0B, 0x11, 0x20));

        for (int colorIndex : {0, 4, 6, 9}) {
            view.setChosenColorIndex(colorIndex);
            QCOMPARE(view.resolution(), 2);
            QCOMPARE(view.jelenpontColor(), view.complementaryColor());
            QCOMPARE(view.jelenpontColor(), Colors::complementaryColor(colorIndex));
            QCOMPARE(popup->grab().toImage(), chrome);
            QCOMPARE(current->text(), QStringLiteral("2"));
            QVERIFY(popup->isVisible());
        }

        QTest::mouseClick(resolutionSegment(popup, 5), Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QCOMPARE(view.jelenpontColor(), Colors::complementaryColor(9));
        QCOMPARE(view.chosenColor(), Colors::chosenColor(9));
        QCOMPARE(popup->grab().toImage().pixelColor(qRound(20 * popup->devicePixelRatioF()),
                                                    qRound(128 * popup->devicePixelRatioF())),
                 QColor(0x17, 0x1D, 0x2D));
    }
    void sourcePopup()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QCOMPARE(view.av(), 0.0);
        const QImage initial = view.grab().toImage();
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        auto *popup = view.findChild<QWidget *>("source-popup");
        auto *field = view.findChild<QLineEdit *>("av-field");
        auto *slider = view.findChild<QSlider *>("av-slider");
        QVERIFY(popup && field && slider && popup->isVisible());
        const QPoint original = popup->pos();
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        QCOMPARE(popup->pos(), original);
        QVERIFY(popup->isVisible());
        field->setText("7.25");
        QCOMPARE(view.av(), 0.0);
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), 7.25);
        QCOMPARE(slider->value(), 100);
        QCOMPARE(field->text(), QString("7.25"));
        for (const auto invalid : {"-1", "nan", "inf", "0x10", ""}) {
            field->setText(invalid);
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(view.av(), 7.25);
            QCOMPARE(field->text(), QString("7.25"));
        }
        field->setText("0.53");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(view.av(), 0.53);
        QCOMPARE(slider->value(), 11);
        slider->setValue(10);
        QCOMPARE(view.av(), 0.5);
        QCOMPARE(field->text(), QString("0.5"));
        QTest::keyClick(field, Qt::Key_Escape);
        QVERIFY(!popup->isVisible());
        QVERIFY(view.grab().toImage() != initial);
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        QVERIFY(popup->isVisible());
        view.resize(300, 260);
        QCoreApplication::processEvents();
        QVERIFY(popup->x() >= 8 && popup->y() >= 8);
        QVERIFY(popup->x() + popup->width() <= view.width() - 8);
        QVERIFY(popup->y() + popup->height() <= view.height() - 8);
        QTest::mouseClick(&view, Qt::LeftButton, {}, {10, 170});
        QVERIFY(!popup->isVisible());
        FixtureView restart;
        QCOMPARE(restart.av(), 0.0);
    }
    void restartDoesNotPersistAv()
    {
        const QString probe = QCoreApplication::applicationDirPath() + "/chaos-session-probe";
        QVERIFY2(QFile::exists(probe), qPrintable(probe));
        const auto runProbe = [&](const QStringList &extra, QString &output) {
            QProcess process;
            QStringList arguments{"-platform", "offscreen", "--session-probe"};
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
            output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
            return true;
        };
        QString first;
        QString second;
        QVERIFY(runProbe({"--session-probe-set-av=7.25"}, first));
        QCOMPARE(first, QStringLiteral("av=7.25"));
        QVERIFY(runProbe({}, second));
        QCOMPARE(second, QStringLiteral("av=0"));
    }
    void popupAtMinimumViewSize()
    {
        FixtureView view;
        view.setMinimumSize(SpaceView::minimumPreviewViewSize());
        auto clockOwner = EmissionClock::open(view, clockConfig(FrameHandling::Drop));
        QVERIFY(clockOwner);
        EmissionClock &clock = *clockOwner;
        RunControls controls(view, clock);
        view.resize(1, 1);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QCOMPARE(view.size(), QSize(260, 432));
        const QPoint source(view.width() / 2, view.height() / 2);
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        auto *popup = view.findChild<QWidget *>("source-popup");
        auto *play = controls.findChild<QToolButton *>("play");
        auto *stop = controls.findChild<QToolButton *>("stop");
        QVERIFY(popup && play && stop && popup->isVisible());
        QCOMPARE(QApplication::widgetAt(view.mapToGlobal(source)), static_cast<QWidget *>(&view));
        for (auto *button : {play, stop})
            QCOMPARE(QApplication::widgetAt(button->mapToGlobal(button->rect().center())), static_cast<QWidget *>(button));
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(popup->isVisible());
        QTest::mouseClick(play, Qt::LeftButton);
        QVERIFY(!popup->isVisible());
        QVERIFY(clock.isRunning());
        clock.stop();
    }
    void clampPopupKeepsControlsAccessible()
    {
        for (bool fromLarger : {false, true}) {
            FixtureView view;
            view.setMinimumSize(SpaceView::minimumPreviewViewSize());
            view.resize(fromLarger ? QSize(640, 600) : SpaceView::minimumPreviewViewSize());
            auto clockOwner = EmissionClock::open(view, clockConfig(FrameHandling::Drop));
            QVERIFY(clockOwner);
            EmissionClock &clock = *clockOwner;
            RunControls controls(view, clock);
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));

            QTest::mousePress(&view, Qt::LeftButton, {}, {20, 20});
            QTest::mouseMove(&view, {100, 100});
            QTest::mouseRelease(&view, Qt::LeftButton, {}, {100, 100});
            const QPointF origin = projectLogical(view, QVector3D());
            const QPointF axis = projectLogical(view, QVector3D(1, 0, 0)) - origin;
            QVERIFY(std::abs(axis.y()) > 1.0);
            const double worldX = -32.0 / axis.y();
            QVERIFY(worldX > 0.0);
            clock.toggle();
            QVERIFY(clock.isRunning());
            QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 1, 2000);
            clock.toggle();
            QCOMPARE(clock.phase(), RunPhase::Paused);
            const qint64 pausedFrame = view.simulationFrame();
            QVERIFY(pausedFrame >= 1);
            view.setAv(worldX * double(framesPerSecond) / double(pausedFrame));
            QVERIFY(near(view.frame()->pointPositionWorld.x(), float(worldX), 1e-4f));
            const QPointF source = projectLogical(view, QVector3D(float(worldX), 0, 0));
            QVERIFY(near(source.y(), origin.y() - 32.0, 1e-3));
            QVERIFY(view.rect().contains(source.toPoint()));

            QTest::mouseClick(&view, Qt::LeftButton, {}, source.toPoint());
            auto *popup = view.findChild<QWidget *>("source-popup");
            auto *play = controls.findChild<QToolButton *>("play");
            auto *stop = controls.findChild<QToolButton *>("stop");
            QVERIFY(popup && play && stop && popup->isVisible());
            if (fromLarger) {
                view.resize(SpaceView::minimumPreviewViewSize());
                QCoreApplication::processEvents();
            }
            QCOMPARE(view.size(), SpaceView::minimumPreviewViewSize());
            QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(popup->geometry()));
            QVERIFY(!popup->geometry().intersects(controls.geometry()));
            for (auto *button : {play, stop}) {
                const QPoint top = button->mapTo(&view, QPoint(button->width() / 2, 4));
                QCOMPARE(QApplication::widgetAt(view.mapToGlobal(top)), static_cast<QWidget *>(button));
            }
            QTest::mouseClick(play, Qt::LeftButton);
            QVERIFY(clock.isRunning());
            QVERIFY(!popup->isVisible());
            clock.stop();
        }
    }
    void resizeKeepsSourceAndControlsAccessible()
    {
        FixtureView view;
        view.setMinimumSize(SpaceView::minimumPreviewViewSize());
        view.resize(960, 640);
        auto clockOwner = EmissionClock::open(view, clockConfig(FrameHandling::Drop));
        QVERIFY(clockOwner);
        EmissionClock &clock = *clockOwner;
        RunControls controls(view, clock);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QTest::mouseClick(&view, Qt::LeftButton, {}, {480, 320});
        auto *popup = view.findChild<QWidget *>("source-popup");
        auto *play = controls.findChild<QToolButton *>("play");
        QVERIFY(popup && play && popup->isVisible());
        view.resize(SpaceView::minimumPreviewViewSize());
        QCoreApplication::processEvents();
        QCOMPARE(QApplication::widgetAt(view.mapToGlobal(QPoint(view.width() / 2, view.height() / 2))),
                 static_cast<QWidget *>(&view));
        QCOMPARE(QApplication::widgetAt(play->mapToGlobal(play->rect().center())), static_cast<QWidget *>(play));
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(popup->geometry()));
        QTest::mouseClick(play, Qt::LeftButton);
        QVERIFY(clock.isRunning());
        QVERIFY(!popup->isVisible());
        clock.stop();
    }
};

QTEST_MAIN(GuiPopupTest)
#include "gui-popup-test.moc"
