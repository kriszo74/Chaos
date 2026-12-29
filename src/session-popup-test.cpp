// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"
#include "colors.h"
#include "emission.h"
#include "gui/session-driver.h"
#include "run-controls.h"
#include "space-view.h"

#include <QAbstractButton>
#include <QAccessible>
#include <QApplication>
#include <QFocusEvent>
#include <QLabel>
#include <QLineEdit>
#include <QSignalSpy>
#include <QSlider>
#include <QTest>
#include <QToolButton>
#include <QWheelEvent>

#include <chrono>
#include <memory>
#include <optional>
#include <string_view>

namespace {

using chaos::interaction::RunPhase;
using chaos::interaction::Session;
using chaos::interaction::SessionInput;
using chaos::interaction::SessionOutcome;

constexpr const char *dropConfig =
    "frame_handling = \"drop\"\n"
    "resolution = 2\n"
    "preview_count = 4\n"
    "alternating_existence = true\n"
    "visible_phase_duration = 1\n"
    "imperceptible_phase_duration = 1\n"
    "complementary_display = false\n";

std::chrono::nanoseconds secondsNs(double seconds)
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double>(seconds));
}

std::optional<Session> openSession(std::string_view bytes)
{
    auto opened = Session::open(bytes, false);
    if (!opened.session)
        return std::nullopt;
    return std::move(*opened.session);
}

class AttachedSession
{
public:
    template <typename Present>
    AttachedSession(SpaceView &view, Session session, Present present) : view_(view)
    {
        driver_ = std::make_unique<SessionDriver>(std::move(session), std::move(present));
        view_.attachSession(driver_.get());
    }

    ~AttachedSession() { view_.attachSession(nullptr); }
    SessionDriver &driver() { return *driver_; }

private:
    SpaceView &view_;
    std::unique_ptr<SessionDriver> driver_;
};

QAbstractButton *colorSwatch(QWidget *popup, int index)
{
    return popup ? popup->findChild<QAbstractButton *>(
                       QStringLiteral("color-swatch-%1").arg(index))
                 : nullptr;
}

QAbstractButton *resolutionSegment(QWidget *popup, int level)
{
    return popup ? popup->findChild<QAbstractButton *>(
                       QStringLiteral("resolution-%1").arg(level))
                 : nullptr;
}

bool focusRingVisible(QWidget *popup, QWidget *control)
{
    const QImage image = popup->grab().toImage();
    const double scale = image.devicePixelRatio();
    const QRect geometry(control->mapTo(popup, QPoint(0, 0)), control->size());
    const QPoint logical(geometry.x() + geometry.width() / 2, geometry.y() - 2);
    const QColor color =
        image.pixelColor(qRound(logical.x() * scale), qRound(logical.y() * scale));
    return color.red() < 140 && color.green() > 160 && color.blue() > 160;
}

void sendFocusEvent(QWidget *widget, QEvent::Type type, Qt::FocusReason reason)
{
    QFocusEvent event(type, reason);
    QApplication::sendEvent(widget, &event);
    widget->update();
    if (QWidget *parent = widget->parentWidget()) {
        parent->update();
        if (QWidget *grandparent = parent->parentWidget())
            grandparent->update();
    }
    QCoreApplication::processEvents();
}

void sessionPopupAccessibilityFocusImpl()
{
    SpaceView view;
    view.resize(760, 560);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    auto clock = EmissionClock::open(view, dropConfig);
    QVERIFY(clock);
    auto *sourcePopup = view.findChild<QWidget *>("source-popup");
    auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
    QVERIFY(sourcePopup && resolutionPopup);

    const QPoint source(view.width() / 2, view.height() / 2);
    QTest::mouseClick(&view, Qt::LeftButton, {}, source);
    QVERIFY(sourcePopup->isVisible());
    QCOMPARE(sourcePopup->size(), QSize(244, 184));
    auto *sourceTitle = sourcePopup->findChild<QLabel *>();
    auto *colorLabel = view.findChild<QLabel *>("source-color-label");
    auto *paletteGroup = view.findChild<QWidget *>("color-palette");
    auto *sourceClose = sourcePopup->findChild<QToolButton *>("source-close");
    auto *field = sourcePopup->findChild<QLineEdit *>("av-field");
    auto *slider = sourcePopup->findChild<QSlider *>("av-slider");
    QVERIFY(sourceTitle && colorLabel && paletteGroup && sourceClose && field && slider);
    QCOMPARE(sourceTitle->text(), QString::fromUtf8("Forrás"));
    QCOMPARE(colorLabel->text(), QString::fromUtf8("Szín"));
    QCOMPARE(paletteGroup->accessibleName(), QStringLiteral("Color"));
    QCOMPARE(paletteGroup->accessibleDescription(),
             QStringLiteral("Current color pair: Turquoise and Coral"));
    QCOMPARE(sourceClose->accessibleName(), QStringLiteral("Close"));
    QCOMPARE(sourceClose->cursor().shape(), Qt::PointingHandCursor);

    const auto &palette = Colors::palette();
    for (int index = 0; index < Colors::paletteSize; ++index) {
        auto *swatch = colorSwatch(sourcePopup, index);
        QVERIFY(swatch);
        QCOMPARE(swatch->accessibleName(), palette[static_cast<std::size_t>(index)].name);
        QCOMPARE(swatch->accessibleDescription(),
                 QStringLiteral("Paired complementary: %1")
                     .arg(palette[static_cast<std::size_t>((index + 5) % 10)].name));
        QVERIFY(swatch->isCheckable());
        QCOMPARE(swatch->isChecked(), index == 0);
        QCOMPARE(swatch->cursor().shape(), Qt::PointingHandCursor);
    }

    // Mouse focus keeps the ring hidden; keyboard focus shows it; regained
    // keyboard/window focus restores it; mouse-focused controls stay unringed.
    auto *swatch0 = colorSwatch(sourcePopup, 0);
    auto *swatch1 = colorSwatch(sourcePopup, 1);
    QTest::mouseClick(swatch0, Qt::LeftButton);
    QVERIFY(swatch0->hasFocus());
    QVERIFY(!focusRingVisible(sourcePopup, swatch0));
    sendFocusEvent(swatch0, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(swatch0, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(!focusRingVisible(sourcePopup, swatch0));

    swatch1->setFocus(Qt::TabFocusReason);
    QTRY_VERIFY(swatch1->hasFocus());
    QVERIFY(focusRingVisible(sourcePopup, swatch1));
    sendFocusEvent(swatch1, QEvent::FocusOut, Qt::OtherFocusReason);
    QVERIFY(!focusRingVisible(sourcePopup, swatch1));
    sendFocusEvent(swatch1, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(focusRingVisible(sourcePopup, swatch1));
    sendFocusEvent(swatch1, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(swatch1, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(focusRingVisible(sourcePopup, swatch1));

    QTest::mouseClick(swatch0, Qt::LeftButton);
    QTRY_VERIFY(swatch0->hasFocus());
    QVERIFY(!focusRingVisible(sourcePopup, swatch0));
    sendFocusEvent(swatch0, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(swatch0, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(!focusRingVisible(sourcePopup, swatch0));

    // Open the resolution popup while the source popup stays open and fixed.
    const QPoint sourceOpened = sourcePopup->pos();
    QTest::mouseClick(&view, Qt::RightButton, {}, {680, 420});
    QVERIFY(resolutionPopup->isVisible());
    QVERIFY(sourcePopup->isVisible());
    QCOMPARE(sourcePopup->pos(), sourceOpened);
    QCOMPARE(resolutionPopup->size(), QSize(244, 136));

    auto *resolutionTitle = view.findChild<QLabel *>("resolution-title");
    auto *resolutionCurrentLabel = view.findChild<QLabel *>("resolution-current-label");
    auto *resolutionCurrent = view.findChild<QLabel *>("resolution-current");
    auto *resolutionHelper = view.findChild<QLabel *>("resolution-helper");
    auto *resolutionGroup = view.findChild<QWidget *>("resolution-group");
    auto *resolutionClose = resolutionPopup->findChild<QToolButton *>("resolution-close");
    QVERIFY(resolutionTitle && resolutionCurrentLabel && resolutionCurrent && resolutionHelper &&
            resolutionGroup && resolutionClose);
    QCOMPARE(resolutionTitle->text(), QString::fromUtf8("Felbontás"));
    QCOMPARE(resolutionCurrentLabel->text(), QString::fromUtf8("Jelenlegi szint"));
    QCOMPARE(resolutionHelper->text(),
             QString::fromUtf8("1 = alapértelmezés (nem választható)"));
    QCOMPARE(resolutionClose->accessibleName(), QStringLiteral("Close"));
    QCOMPARE(resolutionGroup->accessibleName(), QStringLiteral("Resolution"));
    QCOMPARE(resolutionCurrent->accessibleName(), QStringLiteral("Current resolution level"));
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("2"));
    QCOMPARE(resolutionCurrent->accessibleDescription(), QStringLiteral("2"));
    QCOMPARE(resolutionCurrent->focusPolicy(), Qt::NoFocus);

    const int levels[]{2, 5, 10};
    for (int level : levels) {
        auto *segment = resolutionSegment(resolutionPopup, level);
        QVERIFY(segment);
        QCOMPARE(segment->accessibleName(), QStringLiteral("Resolution %1").arg(level));
        QCOMPARE(segment->accessibleDescription(),
                 QStringLiteral("Shells per simulation time unit: %1").arg(level));
        QVERIFY(segment->isCheckable());
        QCOMPARE(segment->isChecked(), level == 2);
        QCOMPARE(segment->cursor().shape(), Qt::PointingHandCursor);
        auto *iface = QAccessible::queryAccessibleInterface(segment);
        QVERIFY(iface);
        QCOMPARE(iface->role(), QAccessible::RadioButton);
        QVERIFY(iface->state().checkable);
        QCOMPARE(bool(iface->state().checked), level == 2);
    }

    // Resolution segment focus behavior and session-backed selection.
    auto *seg2 = resolutionSegment(resolutionPopup, 2);
    auto *seg5 = resolutionSegment(resolutionPopup, 5);
    auto *seg10 = resolutionSegment(resolutionPopup, 10);
    QTest::mouseClick(seg5, Qt::LeftButton);
    QCOMPARE(view.resolution(), 5);
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("5"));
    QCOMPARE(seg5->isChecked(), true);
    QCOMPARE(seg2->isChecked(), false);
    QCOMPARE(sourcePopup->isVisible(), true);
    QCOMPARE(sourcePopup->pos(), sourceOpened);
    QTRY_VERIFY(seg5->hasFocus());
    QVERIFY(!focusRingVisible(resolutionPopup, seg5));
    sendFocusEvent(seg5, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(seg5, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(!focusRingVisible(resolutionPopup, seg5));

    resolutionClose->setFocus(Qt::TabFocusReason);
    QTRY_VERIFY(resolutionClose->hasFocus());
    QTest::keyClick(resolutionClose, Qt::Key_Tab);
    QTRY_VERIFY(seg5->hasFocus());
    QVERIFY(focusRingVisible(resolutionPopup, seg5));
    sendFocusEvent(seg5, QEvent::FocusOut, Qt::OtherFocusReason);
    QVERIFY(!focusRingVisible(resolutionPopup, seg5));
    sendFocusEvent(seg5, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(focusRingVisible(resolutionPopup, seg5));

    QTest::mouseClick(seg10, Qt::LeftButton);
    QCOMPARE(view.resolution(), 10);
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("10"));
    QCOMPARE(seg10->isChecked(), true);
    QTRY_VERIFY(seg10->hasFocus());
    QVERIFY(!focusRingVisible(resolutionPopup, seg10));
    sendFocusEvent(seg10, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(seg10, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(!focusRingVisible(resolutionPopup, seg10));

    // Color selection keeps both popups open and updates accessibility state.
    auto *swatch6 = colorSwatch(sourcePopup, 6);
    QTest::mouseClick(swatch6, Qt::LeftButton);
    QCOMPARE(view.chosenColorIndex(), 6);
    QCOMPARE(view.chosenColor(), QColor(0xFF, 0x6C, 0x05));
    QCOMPARE(view.complementaryColorIndex(), 1);
    QCOMPARE(view.complementaryColor(), QColor(0x17, 0xC4, 0xFE));
    QCOMPARE(paletteGroup->accessibleDescription(),
             QStringLiteral("Current color pair: Orange and Sky blue"));
    QCOMPARE(swatch6->isChecked(), true);
    QCOMPARE(swatch0->isChecked(), false);
    QCOMPARE(resolutionPopup->isVisible(), true);
    QCOMPARE(sourcePopup->isVisible(), true);
    QCOMPARE(sourcePopup->pos(), sourceOpened);
    QCOMPARE(view.resolution(), 10);
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("10"));

    // Escape on a focused source control closes only the source popup.
    field->setFocus(Qt::OtherFocusReason);
    QTRY_VERIFY(field->hasFocus());
    swatch6->setFocus(Qt::TabFocusReason);
    QTRY_VERIFY(swatch6->hasFocus());
    QVERIFY(focusRingVisible(sourcePopup, swatch6));
    QTest::keyClick(swatch6, Qt::Key_Escape);
    QVERIFY(!sourcePopup->isVisible());
    QVERIFY(resolutionPopup->isVisible());
    QTRY_VERIFY(resolutionClose->hasFocus());
    QCOMPARE(view.resolution(), 10);
    QCOMPARE(view.chosenColorIndex(), 6);

    // Keyboard return to the remaining popup restores its focus indicator.
    QTest::keyClick(resolutionClose, Qt::Key_Tab);
    QTRY_VERIFY(seg10->hasFocus());
    QVERIFY(focusRingVisible(resolutionPopup, seg10));
    QTest::keyClick(seg10, Qt::Key_Escape);
    QVERIFY(!resolutionPopup->isVisible());
    QCOMPARE(view.resolution(), 10);
    QCOMPARE(view.chosenColorIndex(), 6);
    QTRY_VERIFY(view.hasFocus());
}

void sessionPopupEffectsCoexistenceImpl()
{
    // Session-backed popup effects through the real EmissionClock adapter.
    {
        SpaceView view;
        view.resize(720, 520);
        auto clock = EmissionClock::open(view, dropConfig);
        QVERIFY(clock);
        RunControls controls(view, *clock);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        auto *play = controls.findChild<QToolButton *>("play");
        auto *stop = controls.findChild<QToolButton *>("stop");
        QVERIFY(sourcePopup && resolutionPopup && play && stop);

        const QPoint source(view.width() / 2, view.height() / 2);
        const auto initial = *view.frame();
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        QVERIFY(!resolutionPopup->isVisible());
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.phase(), RunPhase::Stopped);
        const QPoint sourceOpened = sourcePopup->pos();

        // Right-click resolution request opens while the source popup stays fixed.
        QTest::mouseClick(&view, Qt::RightButton, {}, {640, 430});
        QVERIFY(resolutionPopup->isVisible());
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QCOMPARE(view.frame()->worldToView, initial.worldToView);
        QCOMPARE(view.simulationFrame(), qint64(0));
        const QPoint resolutionOpened = resolutionPopup->pos();

        QTest::mouseClick(&view, Qt::RightButton, {}, {300, 300});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);
        QTest::mouseClick(resolutionPopup, Qt::RightButton, {}, {20, 20});
        QTest::mouseClick(sourcePopup, Qt::RightButton, {}, {20, 20});
        QTest::mouseClick(play, Qt::RightButton);
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QCOMPARE(view.resolution(), 2);
        QCOMPARE(view.phase(), RunPhase::Stopped);

        // Using the resolution popup leaves the source popup open and fixed.
        auto *seg5 = resolutionSegment(resolutionPopup, 5);
        auto *seg10 = resolutionSegment(resolutionPopup, 10);
        QVERIFY(seg5 && seg10);
        QTest::mouseClick(seg5, Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);

        // Using the source popup leaves the resolution popup open and fixed.
        auto *swatch6 = colorSwatch(sourcePopup, 6);
        QVERIFY(swatch6);
        QTest::mouseClick(swatch6, Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 6);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);

        // Clicking the source target is not an outside click for resolution.
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);

        // Focused Escape closes only the popup containing focus.
        sourcePopup->findChild<QLineEdit *>("av-field")->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(sourcePopup->findChild<QLineEdit *>("av-field")->hasFocus());
        QTest::keyClick(sourcePopup->findChild<QLineEdit *>("av-field"), Qt::Key_Escape);
        QVERIFY(!sourcePopup->isVisible());
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(view.resolution(), 5);
        seg10->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(seg10->hasFocus());
        QTest::keyClick(seg10, Qt::Key_Escape);
        QVERIFY(!resolutionPopup->isVisible());
        QCOMPARE(view.resolution(), 5);

        // Outside press closes both and remains an orbit gesture.
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QTest::mouseClick(&view, Qt::RightButton, {}, {640, 430});
        QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
        const auto beforeOrbit = *view.frame();
        QTest::mousePress(&view, Qt::LeftButton, {}, {15, 15});
        QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
        QTest::mouseMove(&view, {150, 80});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {150, 80});
        QVERIFY(view.frame()->worldToView != beforeOrbit.worldToView);

        // Control-bar clicks close both open popups and drive the run session.
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QTest::mouseClick(&view, Qt::RightButton, {}, {640, 430});
        QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
        QTest::mouseClick(play, Qt::LeftButton);
        QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
        QCOMPARE(clock->phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QCOMPARE(view.resolution(), 5);
        QTest::mouseClick(play, Qt::LeftButton);
        QCOMPARE(clock->phase(), RunPhase::Paused);
        QTest::mouseClick(stop, Qt::LeftButton);
        QCOMPARE(clock->phase(), RunPhase::Stopped);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QCOMPARE(view.resolution(), 5);
        QCOMPARE(view.chosenColorIndex(), 6);
    }

    // Popup-only effects do not emit extra phase signals.
    {
        SpaceView view;
        view.resize(600, 440);
        auto clock = EmissionClock::open(view, dropConfig);
        QVERIFY(clock);
        RunControls controls(view, *clock);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QSignalSpy phaseSpy(clock.get(), &EmissionClock::phaseChanged);
        QVERIFY(phaseSpy.isValid());
        clock->toggle();
        QCOMPARE(clock->phase(), RunPhase::Running);
        QCOMPARE(phaseSpy.count(), 1);
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        QTest::mouseClick(&view, Qt::RightButton, {}, {560, 80});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(phaseSpy.count(), 1);
        QCOMPARE(clock->phase(), RunPhase::Running);
        QCOMPARE(view.phase(), RunPhase::Running);
        QTest::mouseClick(&view, Qt::LeftButton, {}, view.rect().center());
        QVERIFY(sourcePopup->isVisible());
        QCOMPARE(phaseSpy.count(), 1);
        QCOMPARE(clock->phase(), RunPhase::Running);
        clock->stop();
        QCOMPARE(phaseSpy.count(), 2);
        QCOMPARE(clock->phase(), RunPhase::Stopped);
        QVERIFY(!sourcePopup->isVisible());
        QVERIFY(!resolutionPopup->isVisible());
    }

    // A popup-only effect preserves a pending Slowdown paint token and the
    // single wake/paint flow.
    {
        constexpr const char *slowdown =
            "frame_handling = \"slowdown\"\n"
            "resolution = 2\n"
            "preview_count = 4\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = false\n";
        auto opened = openSession(slowdown);
        QVERIFY(opened);
        SpaceView view;
        view.resize(600, 440);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        attached.driver().toggle();
        QCOMPARE(attached.driver().view().snapshot.phase, RunPhase::Running);
        const auto pendingPaint = attached.driver().pendingPaintToken();
        QVERIFY(pendingPaint.has_value());
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        const auto beforeRevision = attached.driver().view().snapshot.revision;
        QTest::mouseClick(&view, Qt::RightButton, {}, {540, 80});
        QVERIFY(resolutionPopup->isVisible());
        QCOMPARE(attached.driver().view().snapshot.phase, RunPhase::Running);
        QCOMPARE(attached.driver().view().snapshot.revision, beforeRevision);
        QCOMPARE(attached.driver().pendingPaintToken(), pendingPaint);
        QVERIFY(!attached.driver().pendingWakeToken().has_value());
        attached.driver().painted();
        QVERIFY(!attached.driver().pendingPaintToken().has_value());
        QVERIFY(attached.driver().pendingWakeToken().has_value());
        QTRY_VERIFY_WITH_TIMEOUT(attached.driver().view().snapshot.frame >= 1, 2000);
        attached.driver().stop();
    }

    // Both popups coexist across the automatic Held endpoint.
    {
        auto opened = openSession(dropConfig);
        QVERIFY(opened);
        const auto started =
            opened->dispatch(SessionInput::toggle(), std::chrono::nanoseconds{0});
        QVERIFY(started.outcome == SessionOutcome::Applied && started.effects.wakeToken);
        opened->wake(*started.effects.wakeToken, secondsNs(10.0));
        QCOMPARE(opened->view().snapshot.phase, RunPhase::Held);
        QCOMPARE(opened->view().snapshot.frame, qint64(600));

        SpaceView view;
        view.resize(700, 500);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        AttachedSession attached(view, std::move(*opened),
                                 [&view](const auto &frame, const auto &effects) {
                                     view.presentSessionView(frame, effects);
                                 });
        auto *sourcePopup = view.findChild<QWidget *>("source-popup");
        auto *resolutionPopup = view.findChild<QWidget *>("resolution-popup");
        const auto source = view.rect().center();
        QTest::mouseClick(&view, Qt::LeftButton, {}, source);
        QVERIFY(sourcePopup->isVisible());
        const QPoint sourceOpened = sourcePopup->pos();
        QTest::mouseClick(&view, Qt::RightButton, {}, {630, 400});
        QVERIFY(resolutionPopup->isVisible());
        QVERIFY(sourcePopup->isVisible());
        const QPoint resolutionOpened = resolutionPopup->pos();
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(600));
        QVERIFY(view.previewCircles().isEmpty());

        auto *seg5 = resolutionSegment(resolutionPopup, 5);
        QTest::mouseClick(seg5, Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(600));
        QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);

        auto *swatch6 = colorSwatch(sourcePopup, 6);
        QTest::mouseClick(swatch6, Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 6);
        QCOMPARE(view.phase(), RunPhase::Held);
        QCOMPARE(view.simulationFrame(), qint64(600));
        QCOMPARE(view.resolution(), 5);
        QVERIFY(sourcePopup->isVisible() && resolutionPopup->isVisible());
        QCOMPARE(sourcePopup->pos(), sourceOpened);
        QCOMPARE(resolutionPopup->pos(), resolutionOpened);

        attached.driver().stop();
        QCOMPARE(view.phase(), RunPhase::Stopped);
        QCOMPARE(view.simulationFrame(), qint64(0));
        QVERIFY(!sourcePopup->isVisible() && !resolutionPopup->isVisible());
        QCOMPARE(view.resolution(), 5);
        QCOMPARE(view.chosenColorIndex(), 6);
    }
}

} // namespace

void sessionPopupAccessibilityFocus() { sessionPopupAccessibilityFocusImpl(); }
void sessionPopupEffectsCoexistence() { sessionPopupEffectsCoexistenceImpl(); }
