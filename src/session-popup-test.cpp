// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"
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
#include <QStringList>
#include <QTest>
#include <QToolButton>

#include <array>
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

const std::array<const char *, 10> paletteNames{{
    "Turquoise", "Sky blue", "Azure", "Violet", "Rose",
    "Coral", "Orange", "Amber", "Lime", "Mint"}};

const std::array<const char *, 10> paletteHexes{{
    "#40E0D0", "#17C4FE", "#1D8DFF", "#BD62FE", "#F852B4",
    "#FF5263", "#FF6C05", "#E8C122", "#C5F716", "#39EF90"}};

QString paletteName(int index)
{
    return QString::fromLatin1(paletteNames[static_cast<std::size_t>(index)]);
}

QString pairedName(int index)
{
    return paletteName((index + 5) % 10);
}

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

QColor popupColor(QWidget *widget, const QPoint &logical)
{
    const QImage image = widget->grab().toImage();
    const double scale = image.devicePixelRatio();
    return image.pixelColor(qRound(logical.x() * scale), qRound(logical.y() * scale));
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

class AnnouncementCapture
{
public:
    AnnouncementCapture()
    {
        active_ = this;
        previous_ = QAccessible::installUpdateHandler(&AnnouncementCapture::capture);
    }

    ~AnnouncementCapture()
    {
        QAccessible::installUpdateHandler(previous_);
        active_ = nullptr;
    }

    AnnouncementCapture(const AnnouncementCapture &) = delete;
    AnnouncementCapture &operator=(const AnnouncementCapture &) = delete;

    void clear() { messages_.clear(); }
    const QStringList &messages() const { return messages_; }

private:
    static void capture(QAccessibleEvent *event)
    {
        if (!active_ || !event || event->type() != QAccessible::Announcement)
            return;
        auto *announcement = static_cast<QAccessibleAnnouncementEvent *>(event);
        active_->messages_.append(announcement->message());
    }

    static AnnouncementCapture *active_;
    QAccessible::UpdateHandler previous_ = nullptr;
    QStringList messages_;
};

AnnouncementCapture *AnnouncementCapture::active_ = nullptr;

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
    QCOMPARE(slider->accessibleName(), QStringLiteral("AV"));
    QCOMPARE(field->accessibleName(), QStringLiteral("AV"));

    auto *paletteIface = QAccessible::queryAccessibleInterface(paletteGroup);
    QVERIFY(paletteIface);
    QCOMPARE(paletteIface->role(), QAccessible::Grouping);
    QCOMPARE(paletteIface->text(QAccessible::Name), QStringLiteral("Color"));
    QCOMPARE(paletteIface->text(QAccessible::Description),
             QStringLiteral("Current color pair: Turquoise and Coral"));
    auto *closeIface = QAccessible::queryAccessibleInterface(sourceClose);
    QVERIFY(closeIface);
    QCOMPARE(closeIface->text(QAccessible::Name), QStringLiteral("Close"));
    QVERIFY(closeIface->state().focusable);
    QVERIFY(!closeIface->state().disabled);
    auto *sliderIface = QAccessible::queryAccessibleInterface(slider);
    QVERIFY(sliderIface);
    QCOMPARE(sliderIface->text(QAccessible::Name), QStringLiteral("AV"));
    QVERIFY(sliderIface->state().focusable);
    QVERIFY(!sliderIface->state().disabled);
    auto *fieldIface = QAccessible::queryAccessibleInterface(field);
    QVERIFY(fieldIface);
    QCOMPARE(fieldIface->text(QAccessible::Name), QStringLiteral("AV"));
    QVERIFY(fieldIface->state().focusable);
    QVERIFY(!fieldIface->state().disabled);

    for (int index = 0; index < 10; ++index) {
        auto *swatch = colorSwatch(sourcePopup, index);
        QVERIFY(swatch);
        QCOMPARE(swatch->accessibleName(), paletteName(index));
        QCOMPARE(swatch->accessibleDescription(),
                 QStringLiteral("Paired complementary: %1").arg(pairedName(index)));
        QVERIFY(swatch->isCheckable());
        QCOMPARE(swatch->isChecked(), index == 0);
        QCOMPARE(swatch->cursor().shape(), Qt::PointingHandCursor);
        auto *iface = QAccessible::queryAccessibleInterface(swatch);
        QVERIFY(iface);
        QCOMPARE(iface->role(), QAccessible::RadioButton);
        QCOMPARE(iface->text(QAccessible::Name), paletteName(index));
        QCOMPARE(iface->text(QAccessible::Description),
                 QStringLiteral("Paired complementary: %1").arg(pairedName(index)));
        QVERIFY(iface->state().checkable);
        QCOMPARE(bool(iface->state().checked), index == 0);
        QVERIFY(iface->state().focusable);
        QVERIFY(!iface->state().disabled);
        auto *actions = iface->actionInterface();
        QVERIFY(actions);
        QVERIFY(actions->actionNames().contains(QAccessibleActionInterface::pressAction()));
        QVERIFY(actions->actionNames().contains(QAccessibleActionInterface::toggleAction()));
    }

    // Accessible actions select a swatch through the same UI path.
    auto *swatch3 = colorSwatch(sourcePopup, 3);
    QVERIFY(swatch3);
    auto *swatch3Actions = QAccessible::queryAccessibleInterface(swatch3)->actionInterface();
    QVERIFY(swatch3Actions);
    swatch3Actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(view.chosenColorIndex(), 3);
    QCOMPARE(swatch3->isChecked(), true);
    view.setChosenColorIndex(0);
    QCOMPARE(colorSwatch(sourcePopup, 0)->isChecked(), true);

    // Literal approved palette oracle: reciprocal pairs and displayed colors.
    for (int index = 0; index < 10; ++index) {
        view.setChosenColorIndex(index);
        QCOMPARE(view.chosenColor(), QColor(paletteHexes[static_cast<std::size_t>(index)]));
        QCOMPARE(view.complementaryColor(),
                 QColor(paletteHexes[static_cast<std::size_t>((index + 5) % 10)]));
        QCOMPARE(paletteGroup->accessibleDescription(),
                 QStringLiteral("Current color pair: %1 and %2")
                     .arg(paletteName(index), pairedName(index)));
        QCOMPARE(colorSwatch(sourcePopup, index)->isChecked(), true);
        for (int other = 0; other < 10; ++other)
            QCOMPARE(colorSwatch(sourcePopup, other)->isChecked(), other == index);
    }
    view.setChosenColorIndex(0);
    QCOMPARE(colorSwatch(sourcePopup, 0)->isChecked(), true);

    // Selection announcements are exposed with the approved names and are
    // emitted only for an actual selection change.
    AnnouncementCapture announcements;
    view.setChosenColorIndex(4);
    QCOMPARE(announcements.messages().size(), 1);
    QCOMPARE(announcements.messages().constLast(),
             QStringLiteral("Current color pair: Rose and Mint"));
    view.setChosenColorIndex(4);
    QCOMPARE(announcements.messages().size(), 1);
    announcements.clear();
    view.setChosenColorIndex(0);
    QCOMPARE(announcements.messages().size(), 1);
    QCOMPARE(announcements.messages().constLast(),
             QStringLiteral("Current color pair: Turquoise and Coral"));

    // The pair preview is painted decoration, not a focusable widget.
    QVERIFY(!sourcePopup->findChild<QWidget *>("pair-preview"));
    QCOMPARE(popupColor(sourcePopup, {209, 53}),
             QColor(paletteHexes[0]));
    QCOMPARE(popupColor(sourcePopup, {225, 53}),
             QColor(paletteHexes[5]));

    // Mouse click then keyboard activation then ActiveWindow focus-out/in
    // keeps the ring for a swatch; mouse-focused controls stay unringed.
    auto *swatch0 = colorSwatch(sourcePopup, 0);
    auto *swatch1 = colorSwatch(sourcePopup, 1);
    QTest::mouseClick(swatch0, Qt::LeftButton);
    QVERIFY(swatch0->hasFocus());
    QVERIFY(QAccessible::queryAccessibleInterface(swatch0)->state().focused);
    QVERIFY(!QAccessible::queryAccessibleInterface(swatch1)->state().focused);
    QVERIFY(!focusRingVisible(sourcePopup, swatch0));
    QTest::keyClick(swatch0, Qt::Key_Space);
    QVERIFY(focusRingVisible(sourcePopup, swatch0));
    sendFocusEvent(swatch0, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(swatch0, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(focusRingVisible(sourcePopup, swatch0));
    QTest::keyClick(swatch0, Qt::Key_Return);
    QVERIFY(focusRingVisible(sourcePopup, swatch0));

    QTest::mouseClick(swatch1, Qt::LeftButton);
    QTRY_VERIFY(swatch1->hasFocus());
    QVERIFY(!focusRingVisible(sourcePopup, swatch1));
    sendFocusEvent(swatch1, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(swatch1, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(!focusRingVisible(sourcePopup, swatch1));
    QCOMPARE(view.chosenColorIndex(), 1);
    QCOMPARE(bool(QAccessible::queryAccessibleInterface(swatch1)->state().checked), true);
    QCOMPARE(bool(QAccessible::queryAccessibleInterface(swatch0)->state().checked), false);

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
    auto *resolutionCloseIface = QAccessible::queryAccessibleInterface(resolutionClose);
    QVERIFY(resolutionCloseIface);
    QCOMPARE(resolutionCloseIface->text(QAccessible::Name), QStringLiteral("Close"));
    QVERIFY(resolutionCloseIface->state().focusable);
    QVERIFY(!resolutionCloseIface->state().disabled);
    QCOMPARE(resolutionGroup->accessibleName(), QStringLiteral("Resolution"));
    QCOMPARE(resolutionCurrent->accessibleName(), QStringLiteral("Current resolution level"));
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("2"));
    QCOMPARE(resolutionCurrent->accessibleDescription(), QStringLiteral("2"));
    QCOMPARE(resolutionCurrent->focusPolicy(), Qt::NoFocus);
    auto *resolutionGroupIface = QAccessible::queryAccessibleInterface(resolutionGroup);
    QVERIFY(resolutionGroupIface);
    QCOMPARE(resolutionGroupIface->role(), QAccessible::Grouping);
    QCOMPARE(resolutionGroupIface->text(QAccessible::Name), QStringLiteral("Resolution"));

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
        QVERIFY(iface->state().focusable);
        QVERIFY(!iface->state().disabled);
        auto *actions = iface->actionInterface();
        QVERIFY(actions);
        QVERIFY(actions->actionNames().contains(QAccessibleActionInterface::pressAction()));
        QVERIFY(actions->actionNames().contains(QAccessibleActionInterface::toggleAction()));
    }

    // Resolution segment mouse click, keyboard activation and focus survival.
    auto *seg2 = resolutionSegment(resolutionPopup, 2);
    auto *seg5 = resolutionSegment(resolutionPopup, 5);
    auto *seg10 = resolutionSegment(resolutionPopup, 10);
    auto *seg5Actions = QAccessible::queryAccessibleInterface(seg5)->actionInterface();
    QVERIFY(seg5Actions);
    announcements.clear();
    seg5Actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(view.resolution(), 5);
    QCOMPARE(seg5->isChecked(), true);
    QCOMPARE(announcements.messages().size(), 1);
    QCOMPARE(announcements.messages().constLast(), QStringLiteral("Resolution 5"));
    QTest::mouseClick(seg5, Qt::LeftButton);
    QCOMPARE(view.resolution(), 5);
    QCOMPARE(announcements.messages().size(), 1);
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("5"));
    QCOMPARE(seg5->isChecked(), true);
    QCOMPARE(seg2->isChecked(), false);
    QCOMPARE(sourcePopup->isVisible(), true);
    QCOMPARE(sourcePopup->pos(), sourceOpened);
    QTRY_VERIFY(seg5->hasFocus());
    QVERIFY(!focusRingVisible(resolutionPopup, seg5));
    QTest::keyClick(seg5, Qt::Key_Space);
    QVERIFY(focusRingVisible(resolutionPopup, seg5));
    sendFocusEvent(seg5, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(seg5, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(focusRingVisible(resolutionPopup, seg5));
    QTest::keyClick(seg5, Qt::Key_Return);
    QVERIFY(focusRingVisible(resolutionPopup, seg5));
    QCOMPARE(bool(QAccessible::queryAccessibleInterface(seg5)->state().checked), true);
    QCOMPARE(bool(QAccessible::queryAccessibleInterface(seg2)->state().checked), false);

    QTest::mouseClick(seg10, Qt::LeftButton);
    QCOMPARE(view.resolution(), 10);
    QCOMPARE(resolutionCurrent->text(), QStringLiteral("10"));
    QCOMPARE(seg10->isChecked(), true);
    QTRY_VERIFY(seg10->hasFocus());
    QVERIFY(!focusRingVisible(resolutionPopup, seg10));
    sendFocusEvent(seg10, QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    sendFocusEvent(seg10, QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QVERIFY(!focusRingVisible(resolutionPopup, seg10));

    resolutionClose->setFocus(Qt::TabFocusReason);
    QTRY_VERIFY(resolutionClose->hasFocus());
    QTest::keyClick(resolutionClose, Qt::Key_Tab);
    QTRY_VERIFY(seg10->hasFocus());
    QVERIFY(focusRingVisible(resolutionPopup, seg10));

    // Color selection keeps both popups open and updates accessibility state.
    auto *swatch6 = colorSwatch(sourcePopup, 6);
    QTest::mouseClick(swatch6, Qt::LeftButton);
    QCOMPARE(view.chosenColorIndex(), 6);
    QCOMPARE(view.chosenColor(), QColor("#FF6C05"));
    QCOMPARE(view.complementaryColorIndex(), 1);
    QCOMPARE(view.complementaryColor(), QColor("#17C4FE"));
    QCOMPARE(paletteGroup->accessibleDescription(),
             QStringLiteral("Current color pair: Orange and Sky blue"));
    QCOMPARE(swatch6->isChecked(), true);
    QCOMPARE(swatch0->isChecked(), false);
    QCOMPARE(bool(QAccessible::queryAccessibleInterface(swatch6)->state().checked), true);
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

    // Session-backed minimum view: resize from larger to minimum with popups
    // inside the inset, controls/source clear and popup controls reachable.
    {
        // Specification minimum view from the approved UX contract.
        const QSize minimumView(260, 432);
        SpaceView view;
        view.setMinimumSize(minimumView);
        view.resize(640, 600);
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

        const QPoint sourcePoint(view.width() / 2, view.height() / 2);
        QTest::mouseClick(&view, Qt::LeftButton, {}, sourcePoint);
        QVERIFY(sourcePopup->isVisible());
        view.resize(minimumView);
        QCoreApplication::processEvents();
        QCOMPARE(view.size(), minimumView);
        QVERIFY(sourcePopup->isVisible());
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(sourcePopup->geometry()));
        QVERIFY(!sourcePopup->geometry().intersects(controls.geometry()));
        const QPoint minimumSourcePoint(view.width() / 2, view.height() / 2);
        const QRect sourceTarget(minimumSourcePoint.x() - 12, minimumSourcePoint.y() - 12, 24, 24);
        QVERIFY(!sourcePopup->geometry().intersects(sourceTarget));
        QCOMPARE(QApplication::widgetAt(view.mapToGlobal(minimumSourcePoint)),
                 static_cast<QWidget *>(&view));
        auto *sourceClose = sourcePopup->findChild<QToolButton *>("source-close");
        auto *sourceSlider = sourcePopup->findChild<QSlider *>("av-slider");
        auto *sourceField = sourcePopup->findChild<QLineEdit *>("av-field");
        auto *sourceSwatch = colorSwatch(sourcePopup, 6);
        QVERIFY(sourceClose && sourceSlider && sourceField && sourceSwatch);
        for (QWidget *control : {static_cast<QWidget *>(sourceClose),
                                 static_cast<QWidget *>(sourceSlider),
                                 static_cast<QWidget *>(sourceField),
                                 static_cast<QWidget *>(sourceSwatch)}) {
            const QPoint center = control->mapTo(&view, control->rect().center());
            QVERIFY2(view.rect().adjusted(8, 8, -8, -8).contains(center),
                     qPrintable(control->objectName()));
            QCOMPARE(QApplication::widgetAt(control->mapToGlobal(control->rect().center())),
                     control);
        }
        QTest::mouseClick(sourceSwatch, Qt::LeftButton);
        QCOMPARE(view.chosenColorIndex(), 6);
        QVERIFY(sourcePopup->isVisible());
        QTest::mouseClick(sourceClose, Qt::LeftButton);
        QVERIFY(!sourcePopup->isVisible());

        view.resize(640, 600);
        QCoreApplication::processEvents();
        QTest::mouseClick(&view, Qt::RightButton, {}, {500, 240});
        QVERIFY(resolutionPopup->isVisible());
        view.resize(minimumView);
        QCoreApplication::processEvents();
        QCOMPARE(view.size(), minimumView);
        QVERIFY(resolutionPopup->isVisible());
        QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(resolutionPopup->geometry()));
        QVERIFY(!resolutionPopup->geometry().intersects(controls.geometry()));
        QVERIFY(!resolutionPopup->geometry().intersects(sourceTarget));
        QCOMPARE(QApplication::widgetAt(view.mapToGlobal(minimumSourcePoint)),
                 static_cast<QWidget *>(&view));
        QCOMPARE(QApplication::widgetAt(play->mapToGlobal(play->rect().center())),
                 static_cast<QWidget *>(play));
        QCOMPARE(QApplication::widgetAt(stop->mapToGlobal(stop->rect().center())),
                 static_cast<QWidget *>(stop));
        auto *resolutionClose = resolutionPopup->findChild<QToolButton *>("resolution-close");
        auto *segment5 = resolutionSegment(resolutionPopup, 5);
        QVERIFY(resolutionClose && segment5);
        for (QWidget *control : {static_cast<QWidget *>(resolutionClose),
                                 static_cast<QWidget *>(segment5)}) {
            const QPoint center = control->mapTo(&view, control->rect().center());
            QVERIFY(view.rect().adjusted(8, 8, -8, -8).contains(center));
            QCOMPARE(QApplication::widgetAt(control->mapToGlobal(control->rect().center())),
                     control);
        }
        QTest::mouseClick(segment5, Qt::LeftButton);
        QCOMPARE(view.resolution(), 5);
        QVERIFY(resolutionPopup->isVisible());
        QTest::mouseClick(resolutionClose, Qt::LeftButton);
        QVERIFY(!resolutionPopup->isVisible());
    }
}

} // namespace

void sessionPopupAccessibilityFocus() { sessionPopupAccessibilityFocusImpl(); }
void sessionPopupEffectsCoexistence() { sessionPopupEffectsCoexistenceImpl(); }
