// Created by GPT-6.3 Astra.
// Shared test-only desktop support extracted for story 4.1 by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once
#include "colors.h"
#include "emission.h"
#include "session-driver.h"
#include "run-controls.h"
#include "space-view.h"

#include <QAbstractButton>
#include <QAccessible>
#include <QApplication>
#include <QContextMenuEvent>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMouseEvent>
#include <QProcess>
#include <QSet>
#include <QSignalSpy>
#include <QSlider>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QWheelEvent>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace std::chrono_literals;

namespace {
using chaos::interaction::FrameView;
using chaos::interaction::HitTarget;
using chaos::interaction::PointerAction;
using chaos::interaction::PointerButton;
using chaos::interaction::PointerInput;
using chaos::interaction::Session;
using chaos::interaction::SessionEffects;
using chaos::interaction::SessionInput;
using chaos::interaction::SessionOpenResult;
using chaos::interaction::SessionOutcome;
using chaos::interaction::ShellRole;
using chaos::interaction::SourceRole;
using chaos::interaction::StartupSettings;
using chaos::interaction::WaveGeometry;

constexpr qint64 framesPerSecond = 60;
constexpr qint64 finalFrame = 600;

// Test-local independent geometry and role oracles derived from the
// specification formulas. They do not call production Simulation helpers.
struct SimulationGeometry
{
    double sourceX = 0.0;
    std::vector<WaveGeometry> waves;
};

SimulationGeometry simulationGeometry(qint64 frame, double av, int resolution = 1)
{
    SimulationGeometry geometry;
    const qint64 bounded = std::clamp<qint64>(frame, 0, finalFrame);
    const int effectiveResolution = resolution >= 1 ? resolution : 1;
    const double time = double(bounded) / double(framesPerSecond);
    geometry.sourceX = av * time;
    for (qint64 k = 0; k < 600LL * effectiveResolution / framesPerSecond; ++k) {
        if (qint64(framesPerSecond) * k >= qint64(effectiveResolution) * bounded)
            break;
        const double emissionTime = double(k) / double(effectiveResolution);
        WaveGeometry wave;
        wave.emission = k;
        wave.resolution = effectiveResolution;
        wave.emissionTime = emissionTime;
        wave.centerX = av * emissionTime;
        wave.radius = time - emissionTime;
        if (wave.radius > 0.0)
            geometry.waves.push_back(wave);
    }
    return geometry;
}

ShellRole oracleShellRole(const WaveGeometry &wave, bool alternatingEnabled,
                          bool complementaryDisplayEnabled)
{
    if (!alternatingEnabled)
        return ShellRole::Chosen;
    const int level = wave.resolution >= 1 ? wave.resolution : 1;
    const qint64 impulse = wave.emission / level;
    if (complementaryDisplayEnabled)
        return impulse % 2 == 0 ? ShellRole::Chosen : ShellRole::Paired;
    if (impulse % 2 == 0 || wave.emission % level == 0)
        return ShellRole::Chosen;
    return ShellRole::Hidden;
}

struct ImpulseRendering
{
    bool rendered = false;
    QColor color;
};

ImpulseRendering impulseRendering(const WaveGeometry &wave, bool alternatingEnabled,
                                  int chosenColorIndex, bool complementaryDisplayEnabled)
{
    switch (oracleShellRole(wave, alternatingEnabled, complementaryDisplayEnabled)) {
    case ShellRole::Chosen:
        return {true, Colors::chosenColor(chosenColorIndex)};
    case ShellRole::Paired:
        return {true, Colors::complementaryColor(chosenColorIndex)};
    case ShellRole::Hidden:
        return {};
    }
    return {};
}

QByteArray readConfigBytes(const QString &path, bool *readFailed)
{
    QFile file(path);
    QByteArray bytes;
    bool failed = !file.open(QIODevice::ReadOnly | QIODevice::Text);
    if (!failed) {
        bytes = file.readAll();
        failed = file.error() != QFile::NoError;
    }
    if (readFailed)
        *readFailed = failed;
    return bytes;
}

StartupSettings readStartupSettings(const QString &path)
{
    bool failed = false;
    const QByteArray bytes = readConfigBytes(path, &failed);
    const auto opened = Session::open(
        std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())), failed);
    return opened.settings;
}

FrameHandling readFrameHandling(const QString &path)
{
    return readStartupSettings(path).frameHandling;
}

int readPreviewCount(const QString &path)
{
    return readStartupSettings(path).display.previewCount;
}

int readResolution(const QString &path)
{
    return readStartupSettings(path).simulation.resolution;
}

bool readAlternatingSettings(const QString &path)
{
    return readStartupSettings(path).simulation.alternatingExistence;
}

bool readComplementaryDisplay(const QString &path)
{
    return readStartupSettings(path).display.complementaryDisplay;
}

FrameView sessionViewAt(std::string_view config, qint64 frame, double av = 0.0)
{
    auto opened = Session::open(config, false);
    Session session = std::move(*opened.session);
    if (av != 0.0)
        session.dispatch(SessionInput::setAv(av), std::chrono::nanoseconds{0});
    if (frame > 0) {
        const auto started = session.dispatch(SessionInput::toggle(), std::chrono::nanoseconds{0});
        Q_ASSERT(started.effects.wakeToken.has_value());
        const auto deadline = std::chrono::nanoseconds{
            (frame * 1'000'000'000LL + framesPerSecond - 1) / framesPerSecond};
        session.wake(*started.effects.wakeToken, deadline);
    }
    return session.view();
}

const char *clockConfig(FrameHandling handling)
{
    return handling == FrameHandling::Slowdown ? "frame_handling = \"slowdown\"\n"
                                               : "frame_handling = \"drop\"\n";
}

std::string sessionConfig(FrameHandling handling, int resolution, bool alternating,
                          bool complementaryDisplay, int previewCount = 4)
{
    std::string bytes(clockConfig(handling));
    if (resolution == 2 || resolution == 5 || resolution == 10)
        bytes += "resolution = " + std::to_string(resolution) + "\n";
    bytes += "preview_count = " + std::to_string(previewCount) + "\n";
    if (alternating) {
        bytes += "alternating_existence = true\n"
                 "visible_phase_duration = 1\n"
                 "imperceptible_phase_duration = 1\n";
    }
    if (complementaryDisplay)
        bytes += "complementary_display = true\n";
    return bytes;
}

std::unique_ptr<EmissionClock> openClock(SpaceView &view, FrameHandling handling,
                                         int resolution = 1, bool alternating = false,
                                         bool complementaryDisplay = false, int previewCount = 4)
{
    const std::string bytes =
        sessionConfig(handling, resolution, alternating, complementaryDisplay, previewCount);
    return EmissionClock::open(view, bytes);
}

chaos::interaction::PointerButton pointerButton(Qt::MouseButton button)
{
    if (button == Qt::LeftButton)
        return PointerButton::Left;
    if (button == Qt::RightButton)
        return PointerButton::Right;
    return PointerButton::None;
}

PointerButton pointerButtons(Qt::MouseButtons buttons)
{
    PointerButton mask = PointerButton::None;
    if (buttons & Qt::LeftButton)
        mask = mask | PointerButton::Left;
    if (buttons & Qt::RightButton)
        mask = mask | PointerButton::Right;
    return mask;
}

bool validFixturePosition(const QPointF &position)
{
    if (!std::isfinite(position.x()) || !std::isfinite(position.y()))
        return false;
    return position.x() >= double(std::numeric_limits<int>::min()) &&
           position.x() <= double(std::numeric_limits<int>::max()) &&
           position.y() >= double(std::numeric_limits<int>::min()) &&
           position.y() <= double(std::numeric_limits<int>::max());
}

// Fresh-session synthetic view fixture. It builds a new Interaction Session from
// config bytes, drives it deterministically with virtual monotonic wake times,
// replays recorded semantic camera inputs across rebuilds, and publishes the
// presented FrameView as the view's sole presentation state.
class FixtureView : public SpaceView
{
public:
    FixtureView() { rebuild(); }
    ~FixtureView() override
    {
        SpaceView::attachSession(nullptr);
        driver_.reset();
    }

    void setSimulationFrame(qint64 frame)
    {
        if (hasExternalDriver())
            return;
        desiredFrame_ = std::clamp<qint64>(frame, 0, finalFrame);
        rebuild();
    }

    void setPhase(RunPhase phase)
    {
        if (hasExternalDriver())
            return;
        if (phase == RunPhase::Stopped) {
            desiredFrame_ = 0;
        } else if (phase == RunPhase::Held) {
            desiredFrame_ = finalFrame;
        } else if (phase == RunPhase::Running) {
            if (desiredPhase_ == RunPhase::Held || desiredFrame_ >= finalFrame)
                desiredFrame_ = 0;
        }
        desiredPhase_ = phase;
        rebuild();
    }

    void setPreviewCount(int count)
    {
        if (hasExternalDriver())
            return;
        previewCount_ = count >= 3 && count <= 5 ? count : 4;
        rebuild();
    }

    void setAlternatingEnabled(bool enabled)
    {
        if (hasExternalDriver() || alternatingEnabled_ == enabled)
            return;
        alternatingEnabled_ = enabled;
        rebuild();
    }

    void setComplementaryDisplayEnabled(bool enabled)
    {
        if (hasExternalDriver() || complementaryDisplayEnabled_ == enabled)
            return;
        complementaryDisplayEnabled_ = enabled;
        rebuild();
    }

    void setAv(double value) { SpaceView::setAv(value); }

    void setResolution(int resolution)
    {
        if (resolution == 1 && !hasExternalDriver()) {
            rebuild(1);
            return;
        }
        SpaceView::setResolution(resolution);
    }

protected:
    bool event(QEvent *event) override
    {
        const bool result = SpaceView::event(event);
        switch (event->type()) {
        case QEvent::UngrabMouse:
        case QEvent::Hide:
        case QEvent::Close:
        case QEvent::WindowDeactivate:
            clearGesture();
            break;
        default:
            break;
        }
        return result;
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        const bool valid = validFixturePosition(event->position());
        if (!valid && event->button() == Qt::LeftButton)
            clearGesture();
        const HitTarget target = fixtureHitTarget(event->position());
        PointerInput input = makePointerInput(event, PointerAction::Press, target);
        const auto before = cameraState();
        SpaceView::mousePressEvent(event);
        const auto after = cameraState();
        if (valid && event->button() == Qt::LeftButton) {
            gestureInputs_.clear();
            gestureInputs_.push_back(SessionInput::pointerInput(input));
            gestureCameraChanged_ = before != after;
            gestureActive_ = true;
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        const bool valid = validFixturePosition(event->position());
        HitTarget target = fixtureHitTarget(event->position());
        if (target == HitTarget::Overlay && (event->buttons() & Qt::LeftButton))
            target = HitTarget::Scene;
        PointerInput input = makePointerInput(event, PointerAction::Move, target);
        const auto before = cameraState();
        SpaceView::mouseMoveEvent(event);
        const auto after = cameraState();
        if (valid && gestureActive_) {
            gestureInputs_.push_back(SessionInput::pointerInput(input));
            if (before != after)
                gestureCameraChanged_ = true;
        }
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        const bool valid = validFixturePosition(event->position());
        const HitTarget target = fixtureHitTarget(event->position());
        PointerInput input = makePointerInput(event, PointerAction::Release, target);
        SpaceView::mouseReleaseEvent(event);
        if (event->button() == Qt::LeftButton) {
            if (!valid) {
                clearGesture();
                return;
            }
            if (gestureActive_) {
                gestureInputs_.push_back(SessionInput::pointerInput(input));
                if (gestureCameraChanged_) {
                    for (const SessionInput &recorded : gestureInputs_)
                        cameraHistory_.push_back(recorded);
                }
                clearGesture();
            }
        }
    }

    void wheelEvent(QWheelEvent *event) override
    {
        chaos::interaction::WheelInput wheel;
        wheel.angleX = event->angleDelta().x();
        wheel.angleY = event->angleDelta().y();
        wheel.pixelX = event->pixelDelta().x();
        wheel.pixelY = event->pixelDelta().y();
        const auto before = cameraState();
        SpaceView::wheelEvent(event);
        const auto after = cameraState();
        if (before != after)
            cameraHistory_.push_back(SessionInput::wheelInput(wheel));
    }

private:
    struct CameraState
    {
        double w = 1.0;
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        double log2Zoom = 0.0;
        bool operator==(const CameraState &other) const
        {
            return w == other.w && x == other.x && y == other.y && z == other.z &&
                   log2Zoom == other.log2Zoom;
        }
        bool operator!=(const CameraState &other) const { return !(*this == other); }
    };

    bool hasExternalDriver() const
    {
        const SessionDriver *active = attachedSessionDriver();
        return active && active != driver_.get();
    }

    void clearGesture()
    {
        gestureInputs_.clear();
        gestureActive_ = false;
        gestureCameraChanged_ = false;
    }

    CameraState cameraState() const
    {
        const SessionDriver *active = attachedSessionDriver();
        if (!active)
            return {};
        const FrameView view = active->view();
        return {view.orientation.w, view.orientation.x, view.orientation.y,
                view.orientation.z, view.log2Zoom};
    }

    HitTarget fixtureHitTarget(const QPointF &position) const
    {
        if (!validFixturePosition(position))
            return HitTarget::Scene;
        const QPoint point = position.toPoint();
        const auto popupContains = [&](const char *name) {
            const auto *widget = findChild<QWidget *>(name);
            return widget && widget->isVisible() && widget->geometry().contains(point);
        };
        if (popupContains("source-popup") || popupContains("resolution-popup"))
            return HitTarget::Overlay;
        const auto *controls = findChild<QWidget *>("run-controls");
        if (controls && !controls->geometry().isNull() && controls->geometry().contains(point))
            return HitTarget::Overlay;
        const auto scene = frame();
        if (!scene)
            return HitTarget::Scene;
        const QVector3D ndc = (scene->projection * scene->worldToView).map(scene->pointPositionWorld);
        const QPointF source((1.0 + ndc.x()) * width() / 2.0,
                             (1.0 - ndc.y()) * height() / 2.0);
        if (QRectF(source - QPointF(12, 12), QSizeF(24, 24)).contains(position))
            return HitTarget::Source;
        return HitTarget::Scene;
    }

    PointerInput makePointerInput(const QMouseEvent *event, PointerAction action,
                                  HitTarget target) const
    {
        PointerInput input;
        input.action = action;
        input.changedButton =
            action == PointerAction::Move ? PointerButton::None : pointerButton(event->button());
        input.heldMask = pointerButtons(event->buttons());
        input.x = event->position().x();
        input.y = event->position().y();
        input.target = target;
        input.dragThreshold = QApplication::startDragDistance();
        return input;
    }

    void rebuild(std::optional<int> resolutionOverride = std::nullopt)
    {
        if (hasExternalDriver())
            return;
        const SessionDriver *active = attachedSessionDriver();
        const FrameView current = active ? active->view() : FrameView{};
        const double av = current.snapshot.av;
        const int resolution = resolutionOverride.value_or(current.snapshot.resolution);

        std::string config = "frame_handling = \"drop\"\n";
        if (resolution != 1)
            config += "resolution = " + std::to_string(resolution) + "\n";
        config += "preview_count = " + std::to_string(previewCount_) + "\n";
        if (alternatingEnabled_) {
            config += "alternating_existence = true\n"
                      "visible_phase_duration = 1\n"
                      "imperceptible_phase_duration = 1\n";
        }
        if (complementaryDisplayEnabled_)
            config += "complementary_display = true\n";

        auto opened = Session::open(config, false);
        if (!opened.session)
            return;
        Session session = std::move(*opened.session);

        if (av != 0.0)
            session.dispatch(SessionInput::setAv(av), std::chrono::nanoseconds{0});
        for (const SessionInput &input : cameraHistory_)
            session.dispatch(input, std::chrono::nanoseconds{0});

        qint64 frame = std::clamp<qint64>(desiredFrame_, 0, finalFrame);
        RunPhase phase = desiredPhase_;
        if (phase == RunPhase::Stopped) {
            if (frame > 0)
                phase = RunPhase::Running;
        } else if (phase == RunPhase::Held) {
            frame = finalFrame;
        } else if ((phase == RunPhase::Running || phase == RunPhase::Paused) &&
                   frame >= finalFrame) {
            phase = RunPhase::Held;
            frame = finalFrame;
        }

        if (phase != RunPhase::Stopped) {
            const auto started = session.dispatch(SessionInput::toggle(), std::chrono::nanoseconds{0});
            if (started.outcome != SessionOutcome::Applied)
                return;
            if (frame > 0) {
                if (!started.effects.wakeToken)
                    return;
                const auto deadline = std::chrono::nanoseconds{
                    (frame * 1'000'000'000LL + framesPerSecond - 1) / framesPerSecond};
                session.wake(*started.effects.wakeToken, deadline);
                if (phase == RunPhase::Paused)
                    session.dispatch(SessionInput::toggle(), deadline);
            } else if (phase == RunPhase::Paused) {
                session.dispatch(SessionInput::toggle(), std::chrono::nanoseconds{0});
            }
        }

        auto rebuilt = std::make_unique<SessionDriver>(
            std::move(session), [this](const auto &frameView, const auto &effects) {
                presentSessionView(frameView, effects);
            });
        SpaceView::attachSession(rebuilt.get());
        driver_ = std::move(rebuilt);
    }

    RunPhase desiredPhase_ = RunPhase::Stopped;
    qint64 desiredFrame_ = 0;
    int previewCount_ = 4;
    bool alternatingEnabled_ = false;
    bool complementaryDisplayEnabled_ = false;
    std::unique_ptr<SessionDriver> driver_;
    std::vector<SessionInput> cameraHistory_;
    std::vector<SessionInput> gestureInputs_;
    bool gestureActive_ = false;
    bool gestureCameraChanged_ = false;
};

class ObservedView : public FixtureView
{
public:
    int paints = 0;

    void paintEvent(QPaintEvent *event) override
    {
        SpaceView::paintEvent(event);
        ++paints;
    }
};

void scroll(SpaceView &view, QPoint angle, QPoint pixels = {})
{
    const QPoint pos = view.rect().center();
    QWheelEvent event(pos, view.mapToGlobal(pos), pixels, angle, Qt::NoButton,
                      Qt::NoModifier, Qt::ScrollUpdate, false);
    QApplication::sendEvent(&view, &event);
}

float horizontalScale(const SpaceView &view)
{
    return view.frame()->projection.map(QVector3D(1, 0, -5)).x() * view.width() / 2;
}

void checkFixedPoint(SpaceView &view)
{
    const auto scene = view.frame();
    QVERIFY(scene);
    QCOMPARE(scene->pointPositionWorld, QVector3D(0, 0, 0));

    const QImage image = view.grab().toImage();
    const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
    QCOMPARE(image.pixelColor(center), QColor(64, 224, 208));

    for (int y = -3; y < 3; ++y) {
        for (int x = -3; x < 3; ++x) {
            const auto color = image.pixelColor(center + QPoint(x, y));
            if (std::hypot(x + 0.5, y + 0.5) <= 3)
                QVERIFY(color.green() > color.blue() && color.blue() > color.red());
        }
    }
}

void checkProjection(const SpaceView &view)
{
    const auto scene = view.frame();
    QVERIFY(scene);
    const auto transform = scene->projection * scene->worldToView;
    const auto center = transform.map(QVector3D());
    QVERIFY(std::abs(center.x()) < 1e-5f && std::abs(center.y()) < 1e-5f);
    QVERIFY(std::abs(center.z()) <= 1.0f);
    QVERIFY(qFuzzyCompare(float(scene->worldToView.determinant()), 1.0f));

    const float scale = horizontalScale(view);
    QVERIFY(std::isfinite(scale) && scale > 0);
    for (float depth : {-2.0f, -15.0f}) {
        const auto corner = scene->projection.map(QVector3D(1, 1, depth));
        QCOMPARE(corner.x() * view.width() / 2, scale);
        QCOMPARE(corner.y() * view.height() / 2, scale);
    }
}

void checkEdgeDrop(const QImage &image, const QPoint &direction, int radius)
{
    const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
    const QPoint edge = center + direction * radius;
    const QPoint inside = edge + QPoint(std::min(0, -direction.x()), std::min(0, -direction.y()));
    const int drop = image.pixelColor(inside).green() - image.pixelColor(inside + direction).green();
    QVERIFY(drop >= 6);
}

void checkSurfaceEdge(const QImage &image, int radius)
{
    const QPoint center(qRound(image.width() / 2.0), qRound(image.height() / 2.0));
    QCOMPARE(image.pixelColor(center), QColor(64, 224, 208));
    for (QPoint direction : {QPoint(1, 0), QPoint(-1, 0), QPoint(0, 1), QPoint(0, -1)})
        checkEdgeDrop(image, direction, radius);
}

QImage buttonImage(QToolButton &button)
{
    const QImage bar = button.parentWidget()->grab().toImage();
    const auto scale = bar.devicePixelRatio();
    return bar.copy(QRect(qRound(button.x() * scale), qRound(button.y() * scale),
                          qRound(button.width() * scale), qRound(button.height() * scale)));
}

void checkIndicator(QToolButton &button, bool selected)
{
    const QImage image = buttonImage(button);
    const qreal scale = image.devicePixelRatio();
    int whiteBorderPixels = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const auto color = image.pixelColor(x, y);
            if ((x < 4 * scale || y < 4 * scale ||
                 x >= image.width() - 4 * scale || y >= image.height() - 4 * scale) &&
                color.red() > 245 && color.green() > 245 && color.blue() > 245)
                ++whiteBorderPixels;
        }
    }
    if (selected)
        QVERIFY(whiteBorderPixels > 40 * scale);
    else
        QCOMPARE(whiteBorderPixels, 0);
    QCOMPARE(image.pixelColor(qRound(7 * scale), qRound(7 * scale)), QColor("#171d2d"));
}

void checkUnfilled(const QImage &a, const QImage &b)
{
    QCOMPARE(a.size(), b.size());
    const int margin = qCeil(4 * a.devicePixelRatio());
    for (int y = margin; y < a.height() - margin; ++y)
        for (int x = margin; x < a.width() - margin; ++x)
            QCOMPARE(a.pixel(x, y), b.pixel(x, y));
}

bool near(double actual, double expected, double tolerance = 1e-9)
{
    return std::abs(actual - expected) <= tolerance;
}

QPointF projectLogical(const SpaceView &view, const QVector3D &world)
{
    const auto scene = view.frame();
    if (!scene)
        return {};
    const QVector3D ndc = (scene->projection * scene->worldToView).map(world);
    return QPointF((1.0 + ndc.x()) * view.width() / 2.0,
                   (1.0 - ndc.y()) * view.height() / 2.0);
}

QPointF previewTopPoint(const SpaceView &view, double av)
{
    const auto scene = view.frame();
    const QVector3D xAxis = scene->worldToView.mapVector(QVector3D(1, 0, 0));
    const QPointF origin = projectLogical(view, QVector3D());
    const QPointF center = origin - QPointF(xAxis.x(), -xAxis.y()) * (av * 30.0);
    return center + QPointF(0, -30.0);
}

int maxGreenNear(const QImage &image, const QPointF &logical, double scale)
{
    const QPoint center(qRound(logical.x() * scale), qRound(logical.y() * scale));
    int best = 0;
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x) {
            const QPoint point = center + QPoint(x, y);
            if (image.rect().contains(point))
                best = std::max(best, image.pixelColor(point).green());
        }
    return best;
}

int colorDistance(const QColor &a, const QColor &b)
{
    return std::abs(a.red() - b.red()) + std::abs(a.green() - b.green()) +
           std::abs(a.blue() - b.blue());
}

QColor colorAtLogical(const QImage &image, const QPointF &logical, double scale)
{
    return image.pixelColor(qRound(logical.x() * scale), qRound(logical.y() * scale));
}

bool hasWhiteNear(const QImage &image, const QPointF &logical, double scale, int radius = 1)
{
    const QPoint center(qRound(logical.x() * scale), qRound(logical.y() * scale));
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            const QPoint point = center + QPoint(x, y);
            if (!image.rect().contains(point))
                continue;
            const QColor color = image.pixelColor(point);
            if (color.red() > 235 && color.green() > 235 && color.blue() > 235)
                return true;
        }
    }
    return false;
}

QAbstractButton *colorSwatch(QWidget *popup, int index)
{
    if (!popup)
        return nullptr;
    return popup->findChild<QAbstractButton *>(QStringLiteral("color-swatch-%1").arg(index));
}

QAbstractButton *resolutionSegment(QWidget *popup, int level)
{
    if (!popup)
        return nullptr;
    return popup->findChild<QAbstractButton *>(QStringLiteral("resolution-%1").arg(level));
}

QColor compositeOver(const QColor &background, const QColor &color, double alpha)
{
    const auto mix = [&](int over, int base) { return qRound(over * alpha + base * (1.0 - alpha)); };
    return QColor(mix(color.red(), background.red()), mix(color.green(), background.green()),
                  mix(color.blue(), background.blue()));
}

double relativeLuminance(const QColor &color)
{
    const auto linear = [](int channel) {
        const double value = channel / 255.0;
        return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.red()) + 0.7152 * linear(color.green()) + 0.0722 * linear(color.blue());
}

double contrastRatio(const QColor &a, const QColor &b)
{
    const double first = relativeLuminance(a);
    const double second = relativeLuminance(b);
    return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}

double hueDistanceDegrees(const QColor &a, const QColor &b)
{
    const double first = a.hsvHueF() * 360.0;
    const double second = b.hsvHueF() * 360.0;
    const double difference = std::abs(first - second);
    return std::min(difference, 360.0 - difference);
}

QColor strongestPixelNear(const QImage &image, const QPointF &logical, double scale, const QColor &reference)
{
    const QPoint center(qRound(logical.x() * scale), qRound(logical.y() * scale));
    QColor best = reference;
    int bestDistance = -1;
    for (int y = -3; y <= 3; ++y) {
        for (int x = -3; x <= 3; ++x) {
            const QPoint point = center + QPoint(x, y);
            if (!image.rect().contains(point))
                continue;
            const QColor color = image.pixelColor(point);
            const int distance = colorDistance(color, reference);
            if (distance > bestDistance) {
                bestDistance = distance;
                best = color;
            }
        }
    }
    return best;
}

double shellOpacityFactor(const QColor &pixel, const QColor &background, const QColor &color)
{
    const int pixelChannels[3]{pixel.red(), pixel.green(), pixel.blue()};
    const int backgroundChannels[3]{background.red(), background.green(), background.blue()};
    const int colorChannels[3]{color.red(), color.green(), color.blue()};
    int referenceChannel = 0;
    int largestDelta = -1;
    for (int channel = 0; channel < 3; ++channel) {
        const int delta = std::abs(colorChannels[channel] - backgroundChannels[channel]);
        if (delta > largestDelta) {
            largestDelta = delta;
            referenceChannel = channel;
        }
    }
    if (largestDelta < 20)
        return 0.0;
    return double(pixelChannels[referenceChannel] - backgroundChannels[referenceChannel]) /
           double(colorChannels[referenceChannel] - backgroundChannels[referenceChannel]);
}

bool shellColorMatches(const QColor &pixel, const QColor &background, const QColor &color,
                       double tolerance = 3.0, double maxFactor = 0.25)
{
    const int pixelChannels[3]{pixel.red(), pixel.green(), pixel.blue()};
    const int backgroundChannels[3]{background.red(), background.green(), background.blue()};
    const int colorChannels[3]{color.red(), color.green(), color.blue()};
    int referenceChannel = 0;
    int largestDelta = -1;
    for (int channel = 0; channel < 3; ++channel) {
        const int delta = std::abs(colorChannels[channel] - backgroundChannels[channel]);
        if (delta > largestDelta) {
            largestDelta = delta;
            referenceChannel = channel;
        }
    }
    if (largestDelta < 20)
        return false;
    const double factor = double(pixelChannels[referenceChannel] - backgroundChannels[referenceChannel]) /
                          double(colorChannels[referenceChannel] - backgroundChannels[referenceChannel]);
    if (!(factor > 0.05 && factor < maxFactor))
        return false;
    for (int channel = 0; channel < 3; ++channel) {
        const double predicted = backgroundChannels[channel] +
                                 factor * double(colorChannels[channel] - backgroundChannels[channel]);
        if (std::abs(double(pixelChannels[channel]) - predicted) > tolerance)
            return false;
    }
    return true;
}

QImage sceneRegion(const QImage &image, double scale, int excludedBottom)
{
    return image.copy(QRect(0, 0, image.width(),
                            image.height() - qRound(excludedBottom * scale)));
}

QImage referenceScene(const QSize &size, qint64 frame, double av, double scale)
{
    FixtureView reference;
    reference.resize(size);
    reference.setSimulationFrame(frame);
    reference.setAv(av);
    return sceneRegion(reference.grab().toImage(), scale, 80);
}

QImage referenceScene(const QSize &size, qint64 frame, double av, double scale, int resolution,
                      bool alternating, int chosenIndex, bool complementaryDisplay, RunPhase phase)
{
    FixtureView reference;
    reference.resize(size);
    reference.setChosenColorIndex(chosenIndex);
    reference.setAlternatingEnabled(alternating);
    reference.setComplementaryDisplayEnabled(complementaryDisplay);
    reference.setResolution(resolution);
    reference.setAv(av);
    reference.setSimulationFrame(frame);
    reference.setPhase(phase);
    return sceneRegion(reference.grab().toImage(), scale, 80);
}

void checkGeometryAtFrame(qint64 frame, double av, int resolution)
{
    const auto geometry = simulationGeometry(frame, av, resolution);
    const qint64 bounded = std::clamp<qint64>(frame, 0, finalFrame);
    const double time = double(bounded) / framesPerSecond;
    QVERIFY(near(geometry.sourceX, av * time));
    const qint64 emitted =
        (qint64(resolution) * bounded + framesPerSecond - 1) / framesPerSecond;
    QCOMPARE(int(geometry.waves.size()), int(emitted));
    if (bounded == finalFrame)
        QCOMPARE(int(geometry.waves.size()), 10 * resolution);
    for (qint64 k = 0; k < emitted; ++k) {
        const auto &wave = geometry.waves[static_cast<std::size_t>(k)];
        const double emissionTime = double(k) / double(resolution);
        QCOMPARE(wave.emission, k);
        QCOMPARE(wave.resolution, resolution);
        QVERIFY(near(wave.emissionTime, emissionTime));
        QVERIFY(near(wave.centerX, av * emissionTime));
        QVERIFY(near(wave.radius, time - emissionTime));
        QVERIFY(wave.radius > 0.0);
        QVERIFY(wave.emissionTime < time);
    }
}

struct RenderedTotals
{
    int rendered = 0;
    int chosen = 0;
    int complementary = 0;
};

void checkRenderedImpulses(const SimulationGeometry &geometry, bool alternating, int chosenIndex,
                           bool complementaryDisplay, RenderedTotals *out = nullptr)
{
    const QColor chosen = Colors::chosenColor(chosenIndex);
    const QColor complementary = Colors::complementaryColor(chosenIndex);
    RenderedTotals totals;
    for (const auto &wave : geometry.waves) {
        const int level = wave.resolution >= 1 ? wave.resolution : 1;
        const qint64 impulse = wave.emission / level;
        const bool sharedBoundary = wave.emission % level == 0;
        const ImpulseRendering rendering =
            impulseRendering(wave, alternating, chosenIndex, complementaryDisplay);
        bool expectedRendered = false;
        QColor expectedColor;
        if (!alternating) {
            expectedRendered = true;
            expectedColor = chosen;
        } else if (complementaryDisplay) {
            expectedRendered = true;
            expectedColor = impulse % 2 == 0 ? chosen : complementary;
        } else {
            expectedRendered = impulse % 2 == 0 || sharedBoundary;
            expectedColor = chosen;
        }
        QCOMPARE(rendering.rendered, expectedRendered);
        if (!expectedRendered)
            continue;
        QCOMPARE(rendering.color, expectedColor);
        ++totals.rendered;
        if (rendering.color == chosen)
            ++totals.chosen;
        else if (rendering.color == complementary)
            ++totals.complementary;
        if (sharedBoundary && alternating && complementaryDisplay)
            QCOMPARE(rendering.color, impulse % 2 == 0 ? chosen : complementary);
    }
    if (out)
        *out = totals;
}

void checkHeldGeometry(double av, int resolution)
{
    checkGeometryAtFrame(600, av, resolution);
    QCOMPARE(int(simulationGeometry(600, av, resolution).waves.size()), 10 * resolution);
}

void checkHeldGeometry(double av)
{
    checkHeldGeometry(av, 1);
}

QColor grabbedColorAt(SpaceView &view, const QPointF &logical)
{
    const double scale = view.devicePixelRatioF();
    const QPoint pixel(qRound(logical.x() * scale), qRound(logical.y() * scale));
    const int margin = std::max(2, int(std::ceil(4.0 / scale)));
    const QRect region = QRect(qFloor(logical.x()) - margin, qFloor(logical.y()) - margin,
                               2 * margin + 1, 2 * margin + 1)
                             .intersected(view.rect());
    const QImage image = view.grab(region).toImage();
    const int localX = pixel.x() - qRound(region.left() * scale);
    const int localY = pixel.y() - qRound(region.top() * scale);
    if (!image.rect().contains(QPoint(localX, localY)))
        return {};
    return image.pixelColor(localX, localY);
}

QColor sampleImageBilinear(const QImage &image, const QPointF &point)
{
    // Pixel index i has its center at physical coordinate i + 0.5.
    const double x = std::clamp(point.x() - 0.5, 0.0, double(image.width() - 1));
    const double y = std::clamp(point.y() - 0.5, 0.0, double(image.height() - 1));
    const int x0 = int(std::floor(x));
    const int y0 = int(std::floor(y));
    const int x1 = std::min(x0 + 1, image.width() - 1);
    const int y1 = std::min(y0 + 1, image.height() - 1);
    const double fx = x - x0;
    const double fy = y - y0;
    const QColor c00 = image.pixelColor(x0, y0);
    const QColor c10 = image.pixelColor(x1, y0);
    const QColor c01 = image.pixelColor(x0, y1);
    const QColor c11 = image.pixelColor(x1, y1);
    const auto blend = [&](int a00, int a10, int a01, int a11) {
        const double top = a00 * (1.0 - fx) + a10 * fx;
        const double bottom = a01 * (1.0 - fx) + a11 * fx;
        return qRound(top * (1.0 - fy) + bottom * fy);
    };
    return QColor(blend(c00.red(), c10.red(), c01.red(), c11.red()),
                  blend(c00.green(), c10.green(), c01.green(), c11.green()),
                  blend(c00.blue(), c10.blue(), c01.blue(), c11.blue()));
}

bool shellShadeFactor(const QColor &pixel, const QColor &background, const QColor &color,
                      double *factorOut = nullptr, double *residualOut = nullptr)
{
    const int pixelChannels[3]{pixel.red(), pixel.green(), pixel.blue()};
    const int backgroundChannels[3]{background.red(), background.green(), background.blue()};
    const int colorChannels[3]{color.red(), color.green(), color.blue()};
    double dot = 0.0;
    double norm = 0.0;
    for (int channel = 0; channel < 3; ++channel) {
        const double delta = double(colorChannels[channel] - backgroundChannels[channel]);
        dot += delta * double(pixelChannels[channel] - backgroundChannels[channel]);
        norm += delta * delta;
    }
    if (norm < 100.0)
        return false;
    const double factor = dot / norm;
    double residual = 0.0;
    for (int channel = 0; channel < 3; ++channel) {
        const double predicted = backgroundChannels[channel] +
                                 factor * double(colorChannels[channel] - backgroundChannels[channel]);
        residual = std::max(residual, std::abs(double(pixelChannels[channel]) - predicted));
    }
    if (factorOut)
        *factorOut = factor;
    if (residualOut)
        *residualOut = residual;
    return true;
}

void checkRadialShellParity(const QImage &pairedImage, const QImage &chosenImage,
                            const QPointF &center, double expectedRadius, const QColor &background,
                            const QColor &pairedColor, const QColor &chosenColor)
{
    QCOMPARE(pairedImage.size(), chosenImage.size());
    constexpr int rayCount = 24;
    double minPairedFactor = 1.0;
    double maxPairedFactor = 0.0;
    for (int ray = 0; ray < rayCount; ++ray) {
        const double angle = 2.0 * std::acos(-1.0) * ray / rayCount;
        const QPointF direction(std::cos(angle), std::sin(angle));
        const auto sampleRay = [&](const QImage &image, double radius) {
            return sampleImageBilinear(image, center + direction * radius);
        };
        const auto extentOf = [&](const QImage &image) {
            for (double radius = expectedRadius + 4.0; radius >= 0.0; radius -= 0.25) {
                if (colorDistance(sampleRay(image, radius), background) > 3)
                    return radius;
            }
            return -1.0;
        };

        const double pairedExtent = extentOf(pairedImage);
        const double chosenExtent = extentOf(chosenImage);
        QVERIFY2(pairedExtent >= 0.0,
                 qPrintable(QStringLiteral("no paired extent along ray %1").arg(ray)));
        QVERIFY2(std::abs(pairedExtent - expectedRadius) <= 1.5,
                 qPrintable(QStringLiteral("paired extent %1 expected %2 ray %3")
                                .arg(pairedExtent)
                                .arg(expectedRadius)
                                .arg(ray)));
        QVERIFY2(std::abs(chosenExtent - expectedRadius) <= 1.5,
                 qPrintable(QStringLiteral("chosen extent %1 expected %2 ray %3")
                                .arg(chosenExtent)
                                .arg(expectedRadius)
                                .arg(ray)));
        QVERIFY2(std::abs(pairedExtent - chosenExtent) <= 1.0,
                 qPrintable(QStringLiteral("extent mismatch %1 vs %2 ray %3")
                                .arg(pairedExtent)
                                .arg(chosenExtent)
                                .arg(ray)));

        for (double radius = 0.0; radius <= expectedRadius - 1.0 + 1e-9; radius += 0.5) {
            const QColor pairedPixel = sampleRay(pairedImage, radius);
            const QColor chosenPixel = sampleRay(chosenImage, radius);
            double pairedFactor = 0.0;
            double chosenFactor = 0.0;
            double pairedResidual = 0.0;
            double chosenResidual = 0.0;
            QVERIFY2(shellShadeFactor(pairedPixel, background, pairedColor, &pairedFactor,
                                      &pairedResidual) &&
                         pairedResidual <= 2.5,
                     qPrintable(QStringLiteral("paired shading residual %1 ray %2 r %3")
                                    .arg(pairedResidual)
                                    .arg(ray)
                                    .arg(radius)));
            QVERIFY2(shellShadeFactor(chosenPixel, background, chosenColor, &chosenFactor,
                                      &chosenResidual) &&
                         chosenResidual <= 2.5,
                     qPrintable(QStringLiteral("chosen shading residual %1 ray %2 r %3")
                                    .arg(chosenResidual)
                                    .arg(ray)
                                    .arg(radius)));
            QVERIFY(pairedFactor > 0.0 && pairedFactor < 0.25);
            QVERIFY(chosenFactor > 0.0 && chosenFactor < 0.25);
            if (radius <= expectedRadius - 2.0) {
                QVERIFY(pairedFactor > 0.05);
                QVERIFY(chosenFactor > 0.05);
            }
            QVERIFY2(std::abs(pairedFactor - chosenFactor) <= 0.012,
                     qPrintable(QStringLiteral("factor mismatch %1 vs %2 ray %3 r %4")
                                    .arg(pairedFactor)
                                    .arg(chosenFactor)
                                    .arg(ray)
                                    .arg(radius)));
            minPairedFactor = std::min(minPairedFactor, pairedFactor);
            maxPairedFactor = std::max(maxPairedFactor, pairedFactor);
        }

        for (double radius = std::max(0.0, expectedRadius - 1.0);
             radius <= expectedRadius + 0.5 + 1e-9; radius += 0.25) {
            const QColor pairedPixel = sampleRay(pairedImage, radius);
            const QColor chosenPixel = sampleRay(chosenImage, radius);
            if (colorDistance(pairedPixel, background) <= 3 ||
                colorDistance(chosenPixel, background) <= 3)
                continue;
            double pairedFactor = 0.0;
            double chosenFactor = 0.0;
            double pairedResidual = 0.0;
            double chosenResidual = 0.0;
            QVERIFY2(shellShadeFactor(pairedPixel, background, pairedColor, &pairedFactor,
                                      &pairedResidual) &&
                         pairedResidual <= 3.0,
                     qPrintable(QStringLiteral("edge paired residual %1 ray %2 r %3")
                                    .arg(pairedResidual)
                                    .arg(ray)
                                    .arg(radius)));
            QVERIFY2(shellShadeFactor(chosenPixel, background, chosenColor, &chosenFactor,
                                      &chosenResidual) &&
                         chosenResidual <= 3.0,
                     qPrintable(QStringLiteral("edge chosen residual %1 ray %2 r %3")
                                    .arg(chosenResidual)
                                    .arg(ray)
                                    .arg(radius)));
            QVERIFY2(std::abs(pairedFactor - chosenFactor) <= 0.03,
                     qPrintable(QStringLiteral("edge factor mismatch %1 vs %2 ray %3 r %4")
                                    .arg(pairedFactor)
                                    .arg(chosenFactor)
                                    .arg(ray)
                                    .arg(radius)));
        }
    }
    QVERIFY2(maxPairedFactor - minPairedFactor > 0.02,
             qPrintable(QStringLiteral("diffuse shading range %1")
                            .arg(maxPairedFactor - minPairedFactor)));
}
} // namespace
