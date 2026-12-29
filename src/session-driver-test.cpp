// Created by GPT-6.1 Terra (openai/gpt-6.1-terra).
#include "gui/session-driver.h"
#include "emission.h"
#include "space-view.h"

#include <QtTest>
#include <QLineEdit>

#include <memory>
#include <vector>

void sessionDriverLifecycle()
{
    for (const char *config : {"frame_handling = \"drop\"", "frame_handling = \"slowdown\""}) {
        std::vector<double> observedAv;
        std::vector<int> observedResolution;
        std::vector<long long> observedFrame;
        std::unique_ptr<SessionDriver> driver;
        bool submittedEdit = false;
        driver = SessionDriver::open(
            config, false,
            [&](const auto &view, const auto &effects) {
                observedAv.push_back(view.snapshot.av);
                observedResolution.push_back(view.snapshot.resolution);
                observedFrame.push_back(view.snapshot.frame);
                if (effects.runStarted && !submittedEdit) {
                    submittedEdit = true;
                    driver->setAv(1.5);
                    driver->setResolution(5);
                }
                if (effects.paintToken)
                    driver->painted();
            });

        QVERIFY(driver);
        driver->toggle();
        QVERIFY(submittedEdit);
        QVERIFY(observedAv.size() >= 3);
        QCOMPARE(observedFrame[0], 0);
        QCOMPARE(observedAv[0], 0.0);
        QCOMPARE(observedAv[1], 1.5);
        QCOMPARE(observedResolution[2], 5);
        QTRY_VERIFY_WITH_TIMEOUT(driver->view().snapshot.frame >= 2, 2000);
        driver->toggle();
        const auto paused = driver->view().snapshot;
        QTest::qWait(80);
        QCOMPARE(driver->view().snapshot.frame, paused.frame);
        driver->stop();
        QCOMPARE(driver->view().snapshot.frame, 0);
        QCOMPARE(driver->view().snapshot.av, 1.5);
        QCOMPARE(driver->view().snapshot.resolution, 5);
    }
}

void sessionDesktopLifecycle(SpaceView &view, EmissionClock &clock)
{
    view.resize(320, 240);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    bool coherent = true;
    int changes = 0;
    QObject::connect(&clock, &EmissionClock::phaseChanged, &view, [&](RunPhase phase) {
        coherent = coherent && view.phase() == phase && clock.phase() == phase;
        ++changes;
    });

    clock.toggle();
    QVERIFY(clock.isRunning());
    QCOMPARE(view.phase(), RunPhase::Running);
    QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 2, 2000);
    clock.toggle();
    QVERIFY(clock.isPaused());
    const auto frame = view.simulationFrame();
    view.setAv(7.25);
    view.setResolution(5);
    QCOMPARE(view.simulationFrame(), frame);
    QCOMPARE(view.av(), 7.25);
    QCOMPARE(view.resolution(), 5);
    view.setSimulationFrame(600);
    view.setPhase(RunPhase::Held);
    QCOMPARE(view.simulationFrame(), frame);
    QCOMPARE(view.phase(), RunPhase::Paused);
    QTest::qWait(80);
    QCOMPARE(view.simulationFrame(), frame);
    clock.stop();
    QCOMPARE(view.phase(), RunPhase::Stopped);
    QCOMPARE(view.simulationFrame(), 0);
    QCOMPARE(view.av(), 7.25);
    QCOMPARE(view.resolution(), 5);
    QVERIFY(coherent);
    QCOMPARE(changes, 3);
}

void sessionDriverDelayedPaintAndReadError()
{
    const char *bytes = "frame_handling = \"slowdown\"\nresolution = 10\npreview_count = 5\n"
                        "alternating_existence = true\nvisible_phase_duration = 1\n"
                        "imperceptible_phase_duration = 1\ncomplementary_display = true\n";
    auto failed = SessionDriver::open(bytes, true, {});
    QVERIFY(failed);
    const auto fallback = failed->view();
    QCOMPARE(fallback.snapshot.resolution, 1);
    QCOMPARE(fallback.previewCount, 4);
    QVERIFY(!fallback.snapshot.alternating);
    QVERIFY(!fallback.complementaryDisplay);

    int paintRequests = 0;
    auto driver = SessionDriver::open(bytes, false, [&](const auto &, const auto &effects) {
        if (effects.paintToken)
            ++paintRequests;
    });
    QVERIFY(driver);
    driver->toggle();
    QCOMPARE(paintRequests, 1);
    QTest::qWait(80);
    QCOMPARE(driver->view().snapshot.frame, 0);
    driver->setAv(0.5);
    driver->setResolution(5);
    QCOMPARE(driver->view().snapshot.frame, 0);
    driver->painted();
    driver->painted();
    QTRY_COMPARE_WITH_TIMEOUT(driver->view().snapshot.frame, 1, 2000);
    QTest::qWait(80);
    QCOMPARE(driver->view().snapshot.frame, 1);
    driver->toggle();
    driver->painted();
    QTest::qWait(80);
    QCOMPARE(driver->view().snapshot.frame, 1);
    driver->stop();
}

void sessionDriverHeldEndpoint()
{
    for (const char *bytes : {"frame_handling = \"drop\"\nresolution = 2\n",
                              "frame_handling = \"slowdown\"\nresolution = 2\n"}) {
        std::unique_ptr<SessionDriver> driver;
        bool heldNotification = false;
        driver = SessionDriver::open(bytes, false, [&](const auto &view, const auto &effects) {
            if (effects.phaseChanged && view.snapshot.frame == 600)
                heldNotification = true;
            if (effects.paintToken)
                driver->painted();
        });
        QVERIFY(driver);
        driver->toggle();
        QTRY_COMPARE_WITH_TIMEOUT(driver->view().snapshot.frame, 600, 30000);
        QVERIFY(heldNotification);
        QCOMPARE(driver->view().snapshot.waves.size(), std::size_t(20));
        driver->setAv(1.0);
        driver->setResolution(5);
        const auto held = driver->view().snapshot;
        QCOMPARE(held.frame, 600);
        QCOMPARE(held.sourceX, 10.0);
        QCOMPARE(held.waves.size(), std::size_t(50));
        QTest::qWait(80);
        QCOMPARE(driver->view().snapshot.frame, 600);
        driver->stop();
        QCOMPARE(driver->view().snapshot.frame, 0);
    }
}

void sessionDriverReentrantCancellation()
{
    for (const char *bytes : {"frame_handling = \"drop\"\n", "frame_handling = \"slowdown\"\n"}) {
        std::unique_ptr<SessionDriver> driver;
        bool cancelStart = true;
        bool acknowledge = false;
        driver = SessionDriver::open(bytes, false, [&](const auto &, const auto &effects) {
            if (effects.runStarted && cancelStart) {
                cancelStart = false;
                driver->toggle();
                if (effects.paintToken)
                    driver->painted();
            } else if (effects.paintToken && acknowledge) {
                driver->painted();
            }
        });
        QVERIFY(driver);
        driver->toggle();
        QCOMPARE(driver->view().snapshot.frame, 0);
        QTest::qWait(100);
        QCOMPARE(driver->view().snapshot.frame, 0);
        acknowledge = true;
        driver->toggle();
        QTRY_VERIFY_WITH_TIMEOUT(driver->view().snapshot.frame >= 2, 2000);
        driver->stop();
        QCOMPARE(driver->view().snapshot.frame, 0);
        QTest::qWait(100);
        QCOMPARE(driver->view().snapshot.frame, 0);
    }
}

void sessionDesktopHeldEndpoint(SpaceView &view, EmissionClock &clock)
{
    view.resize(320, 240);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    qint64 lastPainted = -1;
    QObject::connect(&view, &SpaceView::framePainted, &view,
                     [&] { lastPainted = view.simulationFrame(); });
    clock.toggle();
    QTRY_VERIFY_WITH_TIMEOUT(clock.isHeld(), 40000);
    QTRY_COMPARE_WITH_TIMEOUT(lastPainted, qint64(600), 3000);
    QCOMPARE(view.phase(), RunPhase::Held);
    view.setAv(1.0);
    view.setResolution(5);
    QCOMPARE(view.simulationFrame(), 600);
    QVERIFY(view.frame().has_value());
    QCOMPARE(view.frame()->pointPositionWorld.x(), 10.0f);
    QVERIFY(view.previewCircles().isEmpty());
    clock.stop();
    QCOMPARE(view.phase(), RunPhase::Stopped);
    QCOMPARE(view.simulationFrame(), 0);
}

void sessionDriverStalePaintToken()
{
    auto driver = SessionDriver::open("frame_handling = \"slowdown\"\n", false, {});
    QVERIFY(driver);
    driver->toggle();
    const auto oldToken = driver->pendingPaintToken();
    QVERIFY(oldToken.has_value());
    driver->toggle();
    driver->toggle();
    const auto currentToken = driver->pendingPaintToken();
    QVERIFY(currentToken.has_value());
    QVERIFY(*oldToken != *currentToken);
    driver->painted(*oldToken);
    QTest::qWait(100);
    QCOMPARE(driver->view().snapshot.frame, 0);
    driver->painted(*currentToken);
    QTRY_COMPARE_WITH_TIMEOUT(driver->view().snapshot.frame, 1, 2000);
    driver->stop();
}

void sessionDesktopDraftInput(SpaceView &view, EmissionClock &clock)
{
    view.resize(600, 480);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    clock.toggle();
    QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() >= 2, 2000);
    QTest::mouseClick(&view, Qt::LeftButton, {}, QPoint(300, 240));
    auto *field = view.findChild<QLineEdit *>("av-field");
    QVERIFY(field);
    QVERIFY(field->isVisible());
    field->setFocus();
    field->selectAll();
    QTest::keyClicks(field, "7.25");
    const auto frame = view.simulationFrame();
    QTRY_VERIFY_WITH_TIMEOUT(view.simulationFrame() > frame, 2000);
    QCOMPARE(field->text(), QStringLiteral("7.25"));
    QCOMPARE(view.av(), 0.0);
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(view.av(), 7.25);
    clock.stop();
}

void sessionDriverStaleWakeToken()
{
    for (const char *bytes : {"frame_handling = \"drop\"\n", "frame_handling = \"slowdown\"\n"}) {
        auto driver = SessionDriver::open(bytes, false, {});
        QVERIFY(driver);
        const auto timers = driver->findChildren<QChronoTimer *>();
        QCOMPARE(timers.size(), 1);
        driver->toggle();
        if (driver->pendingPaintToken())
            driver->painted();
        const auto oldToken = driver->pendingWakeToken();
        QVERIFY(oldToken.has_value());
        QVERIFY(timers[0]->isActive());
        driver->toggle();
        QVERIFY(!timers[0]->isActive());
        driver->toggle();
        if (driver->pendingPaintToken())
            driver->painted();
        const auto currentToken = driver->pendingWakeToken();
        QVERIFY(currentToken.has_value());
        QVERIFY(*oldToken != *currentToken);
        QVERIFY(timers[0]->isActive());
        driver->wake(*oldToken);
        QVERIFY(driver->pendingWakeToken().has_value());
        QVERIFY(*driver->pendingWakeToken() == *currentToken);
        QVERIFY(timers[0]->isActive());
        QCOMPARE(driver->view().snapshot.frame, 0);
        QTRY_VERIFY_WITH_TIMEOUT(driver->view().snapshot.frame >= 1, 2000);
        driver->toggle();
        const auto pausedFrame = driver->view().snapshot.frame;
        QVERIFY(!timers[0]->isActive());
        driver->wake(*oldToken);
        QTest::qWait(50);
        QCOMPARE(driver->view().snapshot.frame, pausedFrame);
        QVERIFY(!timers[0]->isActive());
        driver->stop();
    }
}
