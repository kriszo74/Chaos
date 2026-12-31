// Created by GPT-6.3 Astra.
// Ticket 6.3 integration tests by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "colors.h"
#include "emission.h"
#include "session-driver.h"
#include "../interaction/internal/camera.h"
#include "../interaction/internal/input.h"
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

void sessionDriverLifecycle();
void sessionDesktopLifecycle(SpaceView &, EmissionClock &);
void sessionDriverDelayedPaintAndReadError();
void sessionDriverHeldEndpoint();
void sessionDriverReentrantCancellation();
void sessionDesktopHeldEndpoint(SpaceView &, EmissionClock &);
void sessionDriverStalePaintToken();
void sessionDesktopDraftInput(SpaceView &, EmissionClock &);
void sessionDriverStaleWakeToken();
void sessionInputRouting();
void sessionCameraPhases();
void sessionCommandPath();
void sessionCoherentPresentation();
void sessionPopupAccessibilityFocus();
void sessionPopupEffectsCoexistence();

class SpaceViewTest : public QObject
{
    Q_OBJECT

private slots:
    void sessionDriverLifecycleTest() { sessionDriverLifecycle(); }
    void sessionDriverDelayedPaintAndReadErrorTest() { sessionDriverDelayedPaintAndReadError(); }
    void sessionDriverHeldEndpointTest() { sessionDriverHeldEndpoint(); }
    void sessionDriverReentrantCancellationTest() { sessionDriverReentrantCancellation(); }
    void sessionDriverStalePaintTokenTest() { sessionDriverStalePaintToken(); }
    void sessionDriverStaleWakeTokenTest() { sessionDriverStaleWakeToken(); }
    void sessionInputRoutingTest() { sessionInputRouting(); }
    void sessionCameraPhasesTest() { sessionCameraPhases(); }
    void sessionCommandPathTest() { sessionCommandPath(); }
    void sessionCoherentPresentationTest() { sessionCoherentPresentation(); }
    void sessionPopupAccessibilityFocusTest() { sessionPopupAccessibilityFocus(); }
    void sessionPopupEffectsCoexistenceTest() { sessionPopupEffectsCoexistence(); }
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
    void geometryDerivation()
    {
        for (double av : {0.0, 0.5, 1.0, 2.0}) {
            const auto state = simulationGeometry(0, av);
            QCOMPARE(state.sourceX, 0.0);
            QVERIFY(state.waves.empty());
        }

        for (double av : {0.0, 0.5, 1.0, 2.0}) {
            const auto state = simulationGeometry(90, av);
            QVERIFY(near(state.sourceX, av * 1.5));
            QCOMPARE(state.waves.size(), std::size_t(2));
            QCOMPARE(state.waves[0].emission, qint64(0));
            QCOMPARE(state.waves[1].emission, qint64(1));
            QVERIFY(near(state.waves[0].centerX, 0.0));
            QVERIFY(near(state.waves[1].centerX, av));
            QVERIFY(near(state.waves[0].radius, 1.5));
            QVERIFY(near(state.waves[1].radius, 0.5));
        }

        for (qint64 frame : {60, 61, 300, 599, 600}) {
            const double time = frame / 60.0;
            for (double av : {0.0, 0.5, 1.0, 2.0}) {
                const auto state = simulationGeometry(frame, av);
                QVERIFY(near(state.sourceX, av * time));
                QVERIFY(!state.waves.empty());
                QVERIFY(near(state.waves.front().centerX, 0.0));
                QVERIFY(near(state.waves.front().radius, time));
                for (const auto &wave : state.waves) {
                    QVERIFY(near(wave.centerX, av * double(wave.emission)));
                    QVERIFY(near(wave.radius, time - double(wave.emission)));
                    QVERIFY(wave.radius > 0.0);
                }
                if (frame == 600) {
                    QCOMPARE(state.waves.size(), std::size_t(10));
                    QVERIFY(near(state.waves.front().radius, 10.0));
                    QVERIFY(near(state.waves.back().radius, 1.0));
                }
            }
        }

        // AV 0 keeps the source and every emission center at the origin.
        const auto symmetric = simulationGeometry(300, 0.0);
        QCOMPARE(symmetric.sourceX, 0.0);
        for (const auto &wave : symmetric.waves)
            QVERIFY(near(wave.centerX, 0.0));

        // AV 1 moves the source together with every wave's forward edge.
        for (qint64 frame : {60, 90, 300, 540}) {
            const double time = frame / 60.0;
            const auto state = simulationGeometry(frame, 1.0);
            QVERIFY(near(state.sourceX, time));
            for (const auto &wave : state.waves)
                QVERIFY(near(wave.centerX + wave.radius, time));
        }

        // 0 < AV < 1 bunches rims toward +x: right gaps shrink, left gaps grow.
        const auto half = simulationGeometry(540, 0.5);
        QVERIFY(half.waves.size() >= 3);
        const double rightGap = (half.waves[0].centerX + half.waves[0].radius) -
                                (half.waves[1].centerX + half.waves[1].radius);
        const double leftGap = (half.waves[1].centerX - half.waves[1].radius) -
                               (half.waves[0].centerX - half.waves[0].radius);
        QVERIFY(near(rightGap, 0.5));
        QVERIFY(near(leftGap, 1.5));
        QVERIFY(rightGap < leftGap);

        // AV > 1 outruns every wave and detaches adjacent shells into a cone.
        const auto fast = simulationGeometry(540, 2.0);
        for (std::size_t i = 0; i < fast.waves.size(); ++i) {
            QVERIFY(fast.waves[i].centerX + fast.waves[i].radius < fast.sourceX);
            if (i > 0) {
                const auto &previous = fast.waves[i - 1];
                const double centerGap = fast.waves[i].centerX - previous.centerX;
                const double radiusGap = previous.radius - fast.waves[i].radius;
                QVERIFY(centerGap > radiusGap);
            }
        }

        // The t = 0 wave radius depends only on simulation time, not AV.
        for (double av : {0.5, 1.0, 2.0})
            QVERIFY(near(simulationGeometry(240, av).waves.front().radius,
                         simulationGeometry(240, 0.0).waves.front().radius));
    }

    void resolutionCadenceGeometry()
    {
        for (int level : {1, 2, 5, 10}) {
            const auto atZero = simulationGeometry(0, 1.25, level);
            QVERIFY(near(atZero.sourceX, 0.0));
            QVERIFY(atZero.waves.empty());

            const auto defaultGeometry = simulationGeometry(600, 0.5);
            const auto baseline = simulationGeometry(600, 0.5, 1);
            QCOMPARE(defaultGeometry.waves.size(), baseline.waves.size());
            for (std::size_t i = 0; i < baseline.waves.size(); ++i) {
                QCOMPARE(defaultGeometry.waves[i].emission, baseline.waves[i].emission);
                QCOMPARE(defaultGeometry.waves[i].resolution, 1);
                QVERIFY(near(defaultGeometry.waves[i].centerX, baseline.waves[i].centerX));
                QVERIFY(near(defaultGeometry.waves[i].radius, baseline.waves[i].radius));
            }

            for (double av : {0.0, 0.5, 1.0, 2.0}) {
                const auto held = simulationGeometry(600, av, level);
                QVERIFY(near(held.sourceX, av * 10.0));
                QCOMPARE(int(held.waves.size()), 10 * level);
                for (int k = 0; k < 10 * level; ++k) {
                    const auto &wave = held.waves[static_cast<std::size_t>(k)];
                    const double emissionTime = double(k) / level;
                    QCOMPARE(wave.emission, qint64(k));
                    QCOMPARE(wave.resolution, level);
                    QVERIFY(near(wave.emissionTime, emissionTime));
                    QVERIFY(near(wave.centerX, av * emissionTime));
                    QVERIFY(near(wave.radius, 10.0 - emissionTime));
                    QVERIFY(wave.radius > 0.0);
                }
            }

            // One second of emission excludes the zero-radius boundary at e = 1.
            const auto oneSecond = simulationGeometry(60, 0.25, level);
            QCOMPARE(int(oneSecond.waves.size()), level);
            for (int k = 0; k < level; ++k) {
                const auto &wave = oneSecond.waves[static_cast<std::size_t>(k)];
                QCOMPARE(wave.emission, qint64(k));
                QCOMPARE(wave.resolution, level);
                QVERIFY(near(wave.emissionTime, double(k) / level));
                QVERIFY(near(wave.radius, 1.0 - double(k) / level));
            }

            // Each impulse [a, a + 1] spans N + 1 spheres at a + j/N; each shared
            // integer boundary appears once, as the outer boundary of the next impulse.
            const auto held = simulationGeometry(600, 0.5, level);
            for (int a = 0; a < 10; ++a) {
                for (int j = 0; j < level; ++j) {
                    const auto &wave = held.waves[static_cast<std::size_t>(a * level + j)];
                    QVERIFY(near(wave.emissionTime, double(a) + double(j) / level));
                }
                QCOMPARE(held.waves[static_cast<std::size_t>(a * level)].emission, qint64(a * level));
                QVERIFY(near(held.waves[static_cast<std::size_t>(a * level)].emissionTime, double(a)));
                if (a < 9) {
                    const auto &inner = held.waves[static_cast<std::size_t>((a + 1) * level)];
                    QVERIFY(near(inner.emissionTime, double(a + 1)));
                    QVERIFY(near(inner.radius, 10.0 - double(a + 1)));
                }
            }

            // Integer-time impulse boundaries are the baseline subset at every level.
            for (int boundary = 0; boundary < 10; ++boundary) {
                const auto &wave = held.waves[static_cast<std::size_t>(boundary * level)];
                const auto &base = baseline.waves[static_cast<std::size_t>(boundary)];
                QVERIFY(near(wave.emissionTime, double(boundary)));
                QVERIFY(near(wave.centerX, base.centerX));
                QVERIFY(near(wave.radius, base.radius));
            }

            // Exact rendered shell set and counts through the shared routing/color rule:
            // alternating disabled renders all 10N spheres chosen; alternating enabled with
            // complementary display disabled renders all N + 1 spheres of each visible
            // impulse (including both shared boundaries) in the chosen color, omits every
            // complementary impulse interior, and totals exactly 5(N + 1).
            constexpr int chosenIndex = 1;
            const QColor chosen = Colors::chosenColor(chosenIndex);
            const QColor complementary = Colors::complementaryColor(chosenIndex);
            QVERIFY(chosen != complementary);
            for (bool alternating : {false, true}) {
                int renderedCount = 0;
                for (const auto &wave : held.waves) {
                    bool expected = !alternating;
                    if (alternating) {
                        expected = false;
                        for (int a = 0; a < 10; a += 2) {
                            if (wave.emission >= qint64(a * level) &&
                                wave.emission <= qint64((a + 1) * level))
                                expected = true;
                        }
                    }
                    const ImpulseRendering rendering = impulseRendering(wave, alternating, chosenIndex, false);
                    QCOMPARE(rendering.rendered, expected);
                    if (!expected)
                        continue;
                    ++renderedCount;
                    QCOMPARE(rendering.color, chosen);
                    QVERIFY(rendering.color != complementary);
                }
                if (!alternating) {
                    QCOMPARE(renderedCount, 10 * level);
                    continue;
                }
                QCOMPARE(renderedCount, 5 * (level + 1));
                // Every visible impulse renders all N + 1 spheres chosen.
                for (int a = 0; a < 10; a += 2) {
                    int perImpulse = 0;
                    for (const auto &wave : held.waves) {
                        if (wave.emission < qint64(a * level) ||
                            wave.emission > qint64((a + 1) * level))
                            continue;
                        const ImpulseRendering rendering = impulseRendering(wave, true, chosenIndex, false);
                        QVERIFY(rendering.rendered);
                        QCOMPARE(rendering.color, chosen);
                        ++perImpulse;
                    }
                    QCOMPARE(perImpulse, level + 1);
                }
                // Every shared integer impulse boundary renders chosen.
                for (int boundary = 0; boundary < 10; ++boundary) {
                    const auto &wave = held.waves[static_cast<std::size_t>(boundary * level)];
                    const ImpulseRendering rendering = impulseRendering(wave, true, chosenIndex, false);
                    QVERIFY(rendering.rendered);
                    QCOMPARE(rendering.color, chosen);
                }
                // Every complementary impulse interior is omitted.
                for (int a = 1; a < 10; a += 2) {
                    for (int j = 1; j < level; ++j) {
                        const auto &wave = held.waves[static_cast<std::size_t>(a * level + j)];
                        QVERIFY(!impulseRendering(wave, true, chosenIndex, false).rendered);
                    }
                }
            }
        }

        // Effective resolution below baseline falls back to N = 1.
        const auto invalid = simulationGeometry(90, 0.5, 0);
        const auto baseline = simulationGeometry(90, 0.5);
        QCOMPARE(invalid.waves.size(), baseline.waves.size());
        for (std::size_t i = 0; i < baseline.waves.size(); ++i) {
            QCOMPARE(invalid.waves[i].resolution, 1);
            QCOMPARE(invalid.waves[i].emission, baseline.waves[i].emission);
            QVERIFY(near(invalid.waves[i].radius, baseline.waves[i].radius));
        }
    }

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

    void frameDeadlines()
    {
        for (auto mode : {FrameHandling::Drop, FrameHandling::Slowdown}) {
            auto opened = Session::open(clockConfig(mode), false);
            QVERIFY(opened.session);
            Session session = std::move(*opened.session);
            QCOMPARE(session.view().snapshot.frame, qint64(0));
            const auto started = session.dispatch(SessionInput::toggle(), 0ns);
            QVERIFY(started.outcome == SessionOutcome::Applied);
            SessionEffects effects = started.effects;
            if (mode == FrameHandling::Slowdown) {
                QVERIFY(effects.paintToken.has_value());
                effects = session.painted(*effects.paintToken, 0ns);
            }
            QVERIFY(effects.wakeToken.has_value());
            for (qint64 frame = 1; frame <= finalFrame; ++frame) {
                const std::chrono::nanoseconds deadline((frame * 1'000'000'000 + 59) / 60);
                QCOMPARE(effects.deadline, deadline);
                const auto early = session.wake(*effects.wakeToken, deadline - 1ns);
                QCOMPARE(session.view().snapshot.frame, frame - 1);
                QVERIFY(early.wakeToken.has_value());
                QCOMPARE(early.deadline, deadline);
                const auto due = session.wake(*early.wakeToken, deadline);
                QCOMPARE(session.view().snapshot.frame, frame);
                if (frame == finalFrame) {
                    QCOMPARE(session.view().snapshot.phase, RunPhase::Held);
                    QVERIFY(!due.wakeToken.has_value());
                    QVERIFY(!due.paintToken.has_value());
                    const auto stale = session.wake(*effects.wakeToken, deadline + 1ns);
                    QVERIFY(!stale.requestRepaint);
                    QCOMPARE(session.view().snapshot.frame, finalFrame);
                    break;
                }
                if (mode == FrameHandling::Drop) {
                    QVERIFY(due.wakeToken.has_value());
                    QVERIFY(!due.paintToken.has_value());
                    effects = due;
                } else {
                    QVERIFY(due.paintToken.has_value());
                    QVERIFY(!due.wakeToken.has_value());
                    effects = session.painted(*due.paintToken, deadline);
                    QVERIFY(effects.wakeToken.has_value());
                }
            }
        }

        // Drop catches up to the held endpoint in one due wake.
        {
            auto opened = Session::open(clockConfig(FrameHandling::Drop), false);
            QVERIFY(opened.session);
            Session session = std::move(*opened.session);
            const auto started = session.dispatch(SessionInput::toggle(), 0ns);
            QVERIFY(started.effects.wakeToken.has_value());
            const auto token = *started.effects.wakeToken;
            session.wake(token, 12500ms);
            QCOMPARE(session.view().snapshot.frame, finalFrame);
            QCOMPARE(session.view().snapshot.phase, RunPhase::Held);
            session.wake(token, 12501ms);
            QCOMPARE(session.view().snapshot.frame, finalFrame);
        }

        // Slowdown advances exactly one frame per due call even after a long delay.
        {
            auto opened = Session::open(clockConfig(FrameHandling::Slowdown), false);
            QVERIFY(opened.session);
            Session session = std::move(*opened.session);
            const auto started = session.dispatch(SessionInput::toggle(), 0ns);
            SessionEffects effects = session.painted(*started.effects.paintToken, 0ns);
            for (qint64 frame = 1; frame <= finalFrame; ++frame) {
                const auto delay = std::chrono::seconds(frame);
                const auto due = session.wake(*effects.wakeToken, delay);
                QCOMPARE(session.view().snapshot.frame, frame);
                if (frame == finalFrame) {
                    QCOMPARE(session.view().snapshot.phase, RunPhase::Held);
                    QVERIFY(!due.paintToken.has_value());
                } else {
                    QVERIFY(due.paintToken.has_value());
                    effects = session.painted(*due.paintToken, delay);
                    QVERIFY(effects.wakeToken.has_value());
                }
            }
        }
    }

    void configuration()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile config(directory.filePath("config.toml"));
        QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Drop);
        for (const auto text : {"", "# no setting\n", "frame_handling = \"drop\"",
                                "frame_handling = \"unknown\"", "frame_handling = slowdown",
                                "frame_handling = \"slowdown\" trailing",
                                "frame_handling = \"slowdown\"\nframe_handling = \"slowdown\""}) {
            QVERIFY(config.open(QIODevice::WriteOnly));
            QCOMPARE(config.write(text), qstrlen(text));
            config.close();
            QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Drop);
        }
        for (const auto text : {"# mode\n  frame_handling = \"slowdown\" # keep every frame\n",
                                "\"frame_handling\" = \"slowdown\"", "'frame_handling' = \"slowdown\""}) {
            QVERIFY(config.open(QIODevice::WriteOnly));
            QCOMPARE(config.write(text), qstrlen(text));
            config.close();
            QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Slowdown);
        }
    }

    void previewConfiguration()
    {
        QTemporaryDir directory;
        QFile config(directory.filePath("config.toml"));
        QCOMPARE(readPreviewCount(config.fileName()), 4);
        for (const auto text : {"preview_count = 2", "preview_count = 6", "preview_count = 3.0", "preview_count = 03",
                                "preview_count = \"3\"", "preview_count = 03x",
                                "preview_count = 3\npreview_count = 4"}) {
            QVERIFY(config.open(QIODevice::WriteOnly | QIODevice::Truncate));
            config.write(text);
            config.close();
            QCOMPARE(readPreviewCount(config.fileName()), 4);
        }
        for (int n : {3, 4, 5}) {
            QVERIFY(config.open(QIODevice::WriteOnly | QIODevice::Truncate));
            config.write(QByteArray("frame_handling = \"slowdown\"\npreview_count = ") + QByteArray::number(n));
            config.close();
            QCOMPARE(readPreviewCount(config.fileName()), n);
            QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Slowdown);
        }
    }

    void startupResolutionAndAlternatingConfiguration()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile config(directory.filePath("config.toml"));
        QCOMPARE(readResolution(config.fileName()), 1);
        QCOMPARE(readAlternatingSettings(config.fileName()), false);
        QCOMPARE(readComplementaryDisplay(config.fileName()), false);
        const auto writeConfig = [&](const QByteArray &text) {
            QVERIFY(config.open(QIODevice::WriteOnly | QIODevice::Truncate));
            QCOMPARE(config.write(text), static_cast<qint64>(text.size()));
            config.close();
        };

        for (const char *text : {"", "# resolution = 2\n", "resolution = 1", "resolution = 0",
                                 "resolution = 3", "resolution = 20", "resolution = -2",
                                 "resolution = 2.0", "resolution = 02", "resolution = \"2\"",
                                 "resolution = 2x", "resolution = 2\nresolution = 5"}) {
            writeConfig(text);
            QCOMPARE(readResolution(config.fileName()), 1);
        }
        writeConfig("resolution = 2");
        QCOMPARE(readResolution(config.fileName()), 2);
        writeConfig("  resolution = 5 # level\n");
        QCOMPARE(readResolution(config.fileName()), 5);
        writeConfig("\"resolution\" = 10\n");
        QCOMPARE(readResolution(config.fileName()), 10);
        writeConfig("'resolution' = 2\n");
        QCOMPARE(readResolution(config.fileName()), 2);

        // Each key validates independently.
        writeConfig("preview_count = 99\nframe_handling = \"bogus\"\nresolution = 5\n");
        QCOMPARE(readResolution(config.fileName()), 5);
        QCOMPARE(readPreviewCount(config.fileName()), 4);
        QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Drop);

        for (const char *text : {"",
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = 1\n",
                                 "alternating_existence = true\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = false\n"
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = yes\n"
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = 1\n"
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = \"true\"\n"
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = true\n"
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = 0\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = 2\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = -1\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = \"1\"\n"
                                 "imperceptible_phase_duration = 1\n",
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 2\n",
                                 "alternating_existence = true\n"
                                 "visible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n"
                                 "imperceptible_phase_duration = 1\n"}) {
            writeConfig(text);
            QCOMPARE(readAlternatingSettings(config.fileName()), false);
        }
        writeConfig("# alternating\n"
                    "alternating_existence = true # on\n"
                    "\"visible_phase_duration\" = 1\n"
                    "imperceptible_phase_duration = 1\n");
        QCOMPARE(readAlternatingSettings(config.fileName()), true);

        // Invalid unrelated keys do not affect valid alternating settings.
        writeConfig("preview_count = 9\n"
                    "frame_handling = \"bogus\"\n"
                    "resolution = 3\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n");
        QCOMPARE(readAlternatingSettings(config.fileName()), true);
        QCOMPARE(readPreviewCount(config.fileName()), 4);
        QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Drop);
        QCOMPARE(readResolution(config.fileName()), 1);

        // Invalid alternating settings do not affect valid resolution/preview keys.
        writeConfig("resolution = 10\n"
                    "preview_count = 5\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 2\n"
                    "imperceptible_phase_duration = 1\n");
        QCOMPARE(readResolution(config.fileName()), 10);
        QCOMPARE(readPreviewCount(config.fileName()), 5);
        QCOMPARE(readAlternatingSettings(config.fileName()), false);

        // Complementary display validates independently: only exact true enables it,
        // and missing/invalid/duplicate values fall back to false.
        for (const char *text : {"",
                                 "# complementary_display = true\n",
                                 "complementary_display = false",
                                 "complementary_display = True",
                                 "complementary_display = \"true\"",
                                 "complementary_display = 1",
                                 "complementary_display = yes",
                                 "complementary_display = true trailing",
                                 "complementary_display = true\ncomplementary_display = true",
                                 "complementary_display = false\ncomplementary_display = true",
                                 "complementary_display = true\ncomplementary_display = false"}) {
            writeConfig(text);
            QCOMPARE(readComplementaryDisplay(config.fileName()), false);
        }
        writeConfig("  complementary_display = true # on\n");
        QCOMPARE(readComplementaryDisplay(config.fileName()), true);
        writeConfig("\"complementary_display\" = true");
        QCOMPARE(readComplementaryDisplay(config.fileName()), true);
        writeConfig("'complementary_display' = true");
        QCOMPARE(readComplementaryDisplay(config.fileName()), true);

        // Complementary display ignores every other key, valid or invalid.
        writeConfig("preview_count = 99\n"
                    "frame_handling = \"bogus\"\n"
                    "resolution = 3\n"
                    "alternating_existence = false\n"
                    "complementary_display = true\n");
        QCOMPARE(readComplementaryDisplay(config.fileName()), true);
        QCOMPARE(readResolution(config.fileName()), 1);
        QCOMPARE(readPreviewCount(config.fileName()), 4);
        QCOMPARE(readFrameHandling(config.fileName()), FrameHandling::Drop);

        // Alternating settings ignore complementary_display and stay independent.
        writeConfig("complementary_display = true\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n");
        QCOMPARE(readAlternatingSettings(config.fileName()), true);
        QCOMPARE(readComplementaryDisplay(config.fileName()), true);
        writeConfig("complementary_display = true\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 2\n"
                    "imperceptible_phase_duration = 1\n");
        QCOMPARE(readAlternatingSettings(config.fileName()), false);
        QCOMPARE(readComplementaryDisplay(config.fileName()), true);
        writeConfig("complementary_display = invalid\n"
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n");
        QCOMPARE(readAlternatingSettings(config.fileName()), true);
        QCOMPARE(readComplementaryDisplay(config.fileName()), false);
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

    void complementaryDisplayImpulseRendering()
    {
        constexpr int chosenIndex = 3;
        const QColor chosen = Colors::chosenColor(chosenIndex);
        const QColor complementary = Colors::complementaryColor(chosenIndex);
        QVERIFY(chosen != complementary);

        for (int level : {1, 2, 5, 10}) {
            const auto held = simulationGeometry(600, 0.5, level);
            QCOMPARE(held.waves.size(), static_cast<std::size_t>(10 * level));
            int enabledChosen = 0;
            int enabledComplementary = 0;
            int disabledRendered = 0;
            int continuousRendered = 0;
            for (const auto &wave : held.waves) {
                const int waveLevel = wave.resolution >= 1 ? wave.resolution : 1;
                const qint64 impulse = wave.emission / waveLevel;
                const bool sharedBoundary = wave.emission % waveLevel == 0;
                QCOMPARE(waveLevel, level);
                QCOMPARE(sharedBoundary, wave.emission % level == 0);
                const QColor expected = impulse % 2 == 0 ? chosen : complementary;

                const ImpulseRendering enabled = impulseRendering(wave, true, chosenIndex, true);
                QVERIFY(enabled.rendered);
                QCOMPARE(enabled.color, expected);
                if (impulse % 2 == 0)
                    ++enabledChosen;
                else
                    ++enabledComplementary;

                const ImpulseRendering disabled = impulseRendering(wave, true, chosenIndex, false);
                const bool visibleImpulse = impulse % 2 == 0;
                QCOMPARE(disabled.rendered, visibleImpulse || sharedBoundary);
                if (disabled.rendered) {
                    ++disabledRendered;
                    QCOMPARE(disabled.color, chosen);
                    QVERIFY(disabled.color != complementary);
                }

                for (bool display : {false, true}) {
                    const ImpulseRendering continuous = impulseRendering(wave, false, chosenIndex, display);
                    QVERIFY(continuous.rendered);
                    QCOMPARE(continuous.color, chosen);
                    QVERIFY(continuous.color != complementary);
                }
                ++continuousRendered;
            }
            QCOMPARE(enabledChosen, 5 * level);
            QCOMPARE(enabledComplementary, 5 * level);
            QCOMPARE(disabledRendered, 5 * (level + 1));
            QCOMPARE(continuousRendered, 10 * level);

            // Shared integer boundaries belong to the impulse starting there:
            // even boundaries chosen, odd boundaries paired complementary.
            for (int boundary = 0; boundary < 10; ++boundary) {
                const auto &wave = held.waves[static_cast<std::size_t>(boundary * level)];
                const ImpulseRendering rendering = impulseRendering(wave, true, chosenIndex, true);
                QVERIFY(rendering.rendered);
                QCOMPARE(rendering.color, boundary % 2 == 0 ? chosen : complementary);
                const ImpulseRendering disabled = impulseRendering(wave, true, chosenIndex, false);
                QVERIFY(disabled.rendered);
                QCOMPARE(disabled.color, chosen);
            }
        }

        // N = 2 impulse-by-impulse color sequence around shared boundaries.
        const auto held2 = simulationGeometry(600, 0.5, 2);
        const std::array<QColor, 6> prefix{
            chosen, chosen, complementary, complementary, chosen, chosen};
        for (int k = 0; k < 6; ++k) {
            const ImpulseRendering rendering =
                impulseRendering(held2.waves[static_cast<std::size_t>(k)], true, chosenIndex, true);
            QVERIFY(rendering.rendered);
            QCOMPARE(rendering.color, prefix[static_cast<std::size_t>(k)]);
        }

        // N = 1 alternates on every integer boundary.
        const auto held1 = simulationGeometry(600, 0.5, 1);
        for (int k = 0; k < 10; ++k) {
            const ImpulseRendering rendering =
                impulseRendering(held1.waves[static_cast<std::size_t>(k)], true, chosenIndex, true);
            QVERIFY(rendering.rendered);
            QCOMPARE(rendering.color, k % 2 == 0 ? chosen : complementary);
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

    void previewAndGestures()
    {
        FixtureView view;
        view.resize(500, 400);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setPreviewCount(3);
        const auto three = view.grab().toImage();
        view.setPreviewCount(4);
        const auto four = view.grab().toImage();
        view.setPreviewCount(5);
        const auto five = view.grab().toImage();
        QVERIFY(three != four && four != five && three != five);
        view.setPreviewCount(4);
        view.setAv(1);
        const auto tangent = view.grab().toImage();
        const auto scale = tangent.devicePixelRatio();
        const auto sample = [&](const QImage &image, int dx, int dy) {
            return image.pixelColor(qRound((250 + dx) * scale), qRound((200 + dy) * scale)).green();
        };
        const auto maxGreen = [&](const QImage &image, int dx, int dy) {
            int result = 0;
            for (int oy = -2; oy <= 2; ++oy)
                for (int ox = -2; ox <= 2; ++ox)
                    result = std::max(result, sample(image, dx + ox, dy + oy));
            return result;
        };
        const int background = view.frame()->background.green();
        QVERIFY(std::max(sample(four, 29, 0), sample(four, 30, 0)) >
                std::max(sample(tangent, 29, 0), sample(tangent, 30, 0)) + 10);
        QVERIFY(maxGreen(four, 0, -30) > background + 10);
        QVERIFY(maxGreen(tangent, -30, -30) > background + 10);
        view.setAv(0.5);
        const auto half = view.grab().toImage();
        QVERIFY(maxGreen(half, -15, -30) > background + 10);
        QVERIFY(sample(half, 0, -30) < background + 10);
        view.setAv(7.25);
        QVERIFY(view.grab().toImage() != tangent);
        view.setAv(-1);
        QCOMPARE(view.av(), 7.25);
        QTest::mousePress(&view, Qt::LeftButton, {}, {250, 200});
        QTest::mouseMove(&view, {290, 200});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {290, 200});
        auto *popup = view.findChild<QWidget *>("source-popup");
        QVERIFY(popup && !popup->isVisible());
        QTest::mouseClick(&view, Qt::LeftButton, {}, {250, 200});
        QVERIFY(popup->isVisible());
        auto *close = view.findChild<QToolButton *>("source-close");
        QTest::mouseClick(close, Qt::LeftButton);
        QVERIFY(!popup->isVisible());
        view.setPhase(RunPhase::Running);
        const QImage running = view.grab().toImage();
        QVERIFY(running != five);
        view.setPhase(RunPhase::Paused);
        QCOMPARE(view.grab().toImage(), running);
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

    void liveInputAndBackground()
    {
        ObservedView view;
        view.resize(320, 240);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const auto initial = *view.frame();
        QVERIFY(!initial.shadowsEnabled);
        const QImage before = view.grab().toImage();
        QVERIFY(!before.isNull());
        const QColor color = before.pixelColor(0, 0);
        QVERIFY(color.red() < color.blue() && color.green() < color.blue());
        QVERIFY(color.blue() <= 16 && color.alpha() == 255);
        QCOMPARE(color, initial.background);
        checkFixedPoint(view);

        QTest::mousePress(&view, Qt::LeftButton, {}, {160, 120});
        int paints = view.paints;
        QTest::mouseMove(&view, {240, 120});
        const auto dragged = *view.frame();
        const auto eyeBefore = initial.worldToView.inverted().map(QVector3D());
        const auto eyeAfter = dragged.worldToView.inverted().map(QVector3D());
        QVERIFY(eyeAfter.x() != eyeBefore.x());
        QCOMPARE(eyeAfter.length(), eyeBefore.length());
        QCOMPARE(dragged.lightPositionWorld, initial.lightPositionWorld);
        checkProjection(view);
        QTRY_VERIFY(view.paints > paints);
        checkFixedPoint(view);
        const auto rotated = view.grab().toImage();
        QVERIFY(rotated != before);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {240, 120});

        paints = view.paints;
        scroll(view, {0, 120});
        const auto zoomed = *view.frame();
        QVERIFY(zoomed.projection != dragged.projection);
        QCOMPARE(zoomed.worldToView, dragged.worldToView);
        QCOMPARE(zoomed.lightPositionWorld, initial.lightPositionWorld);
        QVERIFY(!zoomed.shadowsEnabled);
        checkProjection(view);
        QTRY_VERIFY(view.paints > paints);
        QCOMPARE(view.grab().toImage(), rotated);
    }

    void fixedPointAcrossZoomAndResize()
    {
        FixtureView view;
        view.resize(320, 240);
        for (int delta : {0, 960, -1920, 1000000, -1000000}) {
            scroll(view, {0, delta});
            checkFixedPoint(view);
        }
        view.resize(241, 321);
        checkFixedPoint(view);
    }

    void cameraEngineParity()
    {
        constexpr double tolerance = 1e-5;
        const auto compareOrientation = [&](const SpaceView &view,
                                            const chaos::interaction::Camera &camera) {
            const auto scene = view.frame();
            QVERIFY(scene);
            const chaos::interaction::Quaternion &q = camera.orientation;
            QVERIFY(std::abs(std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z) - 1.0) <=
                    tolerance);
            const QQuaternion pure(q.w, q.x, q.y, q.z);
            for (const QVector3D &basis :
                 {QVector3D(1, 0, 0), QVector3D(0, 1, 0), QVector3D(0, 0, 1)}) {
                const QVector3D live = scene->worldToView.mapVector(basis);
                const QVector3D expected = pure.rotatedVector(basis);
                QVERIFY((live - expected).length() <= tolerance);
            }
        };
        const auto compareZoom = [&](const SpaceView &view,
                                     const chaos::interaction::Camera &camera) {
            const double expectedScale =
                60.0 * std::exp2(camera.log2Zoom) / view.devicePixelRatioF();
            QVERIFY(std::abs(std::log2(horizontalScale(view) / expectedScale)) <= tolerance);
        };
        const auto input = [](chaos::interaction::PointerAction action,
                              chaos::interaction::PointerButton changed,
                              chaos::interaction::PointerButton held, double x, double y,
                              chaos::interaction::HitTarget target, double threshold) {
            return chaos::interaction::PointerInput{action, changed, held, x, y, target,
                                                    threshold};
        };
        const auto left = chaos::interaction::PointerButton::Left;
        const auto none = chaos::interaction::PointerButton::None;
        const auto scene = chaos::interaction::HitTarget::Scene;
        const auto source = chaos::interaction::HitTarget::Source;
        const int dragThreshold = QApplication::startDragDistance();
        const double threshold = dragThreshold;
        const int belowOffset = std::min(dragThreshold - 1, 11);

        // Orbit parity: background drag (scene target) and source threshold
        // crossing share the same quaternion policy as the live Qt handler.
        FixtureView orbitView;
        orbitView.resize(400, 400);
        chaos::interaction::InputEngine orbitEngine;
        QTest::mousePress(&orbitView, Qt::LeftButton, {}, {10, 10});
        orbitEngine.dispatch(input(chaos::interaction::PointerAction::Press, left, left,
                                   10, 10, scene, threshold));
        for (QPoint point : {QPoint(190, 190), QPoint(370, 370)}) {
            QTest::mouseMove(&orbitView, point);
            orbitEngine.dispatch(input(chaos::interaction::PointerAction::Move, none, left,
                                       point.x(), point.y(), scene, threshold));
            compareOrientation(orbitView, orbitEngine.camera());
        }
        QTest::mouseRelease(&orbitView, Qt::LeftButton, {}, {370, 370});
        orbitEngine.dispatch(input(chaos::interaction::PointerAction::Release, left, none,
                                   370, 370, scene, threshold));
        compareOrientation(orbitView, orbitEngine.camera());

        // Wheel parity across angle, horizontal/zero no-op, pixel fallback and
        // both clamps.
        FixtureView wheelView;
        wheelView.resize(500, 400);
        chaos::interaction::InputEngine wheelEngine;
        struct WheelCase
        {
            QPoint angle;
            QPoint pixel;
        };
        const std::array<WheelCase, 11> wheelCases{{
            {{0, 120}, {}},
            {{120, 0}, {}},
            {{}, {}},
            {{}, {0, -10}},
            {{}, {10, 0}},
            {{0, 120}, {0, -10}},
            {{120, 0}, {0, 10}},
            {{0, 1000000}, {}},
            {{0, -120}, {}},
            {{0, -1000000}, {}},
            {{0, 120}, {}},
        }};
        for (const WheelCase &wheelCase : wheelCases) {
            scroll(wheelView, wheelCase.angle, wheelCase.pixel);
            wheelEngine.dispatchWheel(chaos::interaction::WheelInput{
                double(wheelCase.angle.x()), double(wheelCase.angle.y()),
                double(wheelCase.pixel.x()), double(wheelCase.pixel.y())});
            compareZoom(wheelView, wheelEngine.camera());
            compareOrientation(wheelView, wheelEngine.camera());
        }

        // Source threshold parity: below-threshold move keeps the click and
        // opens the popup on release; crossing orbits the full press delta and
        // suppresses the popup.
        FixtureView clickView;
        clickView.resize(500, 400);
        clickView.show();
        QVERIFY(QTest::qWaitForWindowExposed(&clickView));
        auto *sourcePopup = clickView.findChild<QWidget *>("source-popup");
        QVERIFY(sourcePopup && !sourcePopup->isVisible());
        chaos::interaction::InputEngine clickEngine;
        const QPoint sourceCenter(250, 200);
        QTest::mousePress(&clickView, Qt::LeftButton, {}, sourceCenter);
        clickEngine.dispatch(input(chaos::interaction::PointerAction::Press, left, left,
                                   250, 200, source, threshold));
        const QPoint belowPoint = sourceCenter + QPoint(belowOffset, 0);
        QTest::mouseMove(&clickView, belowPoint);
        const auto below = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Move, none, left, 250 + belowOffset,
                  200, source, threshold));
        QVERIFY(!below.cameraChanged);
        compareOrientation(clickView, clickEngine.camera());
        QTest::mouseRelease(&clickView, Qt::LeftButton, {}, belowPoint);
        const auto clickRelease = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Release, left, none,
                  250 + belowOffset, 200, source, threshold));
        QVERIFY(clickRelease.requestSourcePopup);
        QVERIFY(sourcePopup->isVisible());
        clickView.closeSourcePopup();
        QVERIFY(!sourcePopup->isVisible());

        QTest::mousePress(&clickView, Qt::LeftButton, {}, sourceCenter);
        clickEngine.dispatch(input(chaos::interaction::PointerAction::Press, left, left,
                                   250, 200, source, threshold));
        const QPoint crossingPoint = sourceCenter + QPoint(dragThreshold, 0);
        QTest::mouseMove(&clickView, sourceCenter + QPoint(belowOffset, 0));
        clickEngine.dispatch(input(chaos::interaction::PointerAction::Move, none, left,
                                   250 + belowOffset, 200, source, threshold));
        QTest::mouseMove(&clickView, crossingPoint);
        const auto crossing = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Move, none, left,
                  250 + dragThreshold, 200, source, threshold));
        QVERIFY(crossing.cameraChanged);
        compareOrientation(clickView, clickEngine.camera());
        QTest::mouseRelease(&clickView, Qt::LeftButton, {}, crossingPoint);
        const auto dragRelease = clickEngine.dispatch(
            input(chaos::interaction::PointerAction::Release, left, none,
                  250 + dragThreshold, 200, source, threshold));
        QVERIFY(!dragRelease.requestSourcePopup);
        QVERIFY(!sourcePopup->isVisible());
        compareOrientation(clickView, clickEngine.camera());

        clickView.hide();
        orbitView.hide();
        wheelView.hide();
    }

    void diagonalOrbitIgnoresEventCoalescing()
    {
        FixtureView single, split;
        const auto initialEye = single.frame()->worldToView.inverted().map(QVector3D());
        for (auto *view : {&single, &split}) {
            view->resize(400, 400);
            QTest::mousePress(view, Qt::LeftButton, {}, {10, 10});
            if (view == &split)
                QTest::mouseMove(view, {190, 190});
            QTest::mouseMove(view, {370, 370});
            QTest::mouseRelease(view, Qt::LeftButton, {}, {370, 370});
        }

        const auto one = single.frame()->worldToView;
        const auto two = split.frame()->worldToView;
        QVERIFY((one.inverted().map(QVector3D()) - initialEye).length() > 1e-4f);
        for (int i = 0; i < 16; ++i)
            QVERIFY(std::abs(one.constData()[i] - two.constData()[i]) < 1e-5f);
    }

    void orbitThroughVerticalAndRestart()
    {
        FixtureView view;
        view.resize(500, 500);
        const auto initial = view.frame()->worldToView;
        QTest::mousePress(&view, Qt::LeftButton, {}, {40, 20});
        QTest::mouseMove(&view, {40, 200});
        checkProjection(view);
        const auto vertical = view.frame()->worldToView;
        QVERIFY(qFuzzyCompare(std::abs(vertical.mapVector(QVector3D(0, 1, 0)).z()), 1.0f));
        QTest::mouseMove(&view, {40, 380});
        checkProjection(view);
        QVERIFY(view.frame()->worldToView != vertical);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {40, 380});

        // Reverse both moves starting from a different press position.
        QTest::mousePress(&view, Qt::LeftButton, {}, {300, 450});
        QTest::mouseMove(&view, {300, 90});
        QTest::mouseRelease(&view, Qt::LeftButton, {}, {300, 90});
        checkProjection(view);
        const auto restored = view.frame()->worldToView;
        for (int i = 0; i < 16; ++i)
            QVERIFY(std::abs(restored.constData()[i] - initial.constData()[i]) < 1e-5f);
    }

    void wheelDirectionAndLimits()
    {
        FixtureView view;
        const float initial = horizontalScale(view);
        scroll(view, {0, 120});
        QVERIFY(horizontalScale(view) > initial);
        scroll(view, {0, -120});
        QCOMPARE(horizontalScale(view), initial);
        scroll(view, {120, 0});
        scroll(view, {});
        QCOMPARE(horizontalScale(view), initial);
        scroll(view, {}, {0, -10});
        QVERIFY(horizontalScale(view) < initial);

        scroll(view, {0, 1000000});
        checkProjection(view);
        const float maximum = horizontalScale(view);
        QVERIFY(maximum > initial);
        scroll(view, {0, -120});
        QVERIFY(horizontalScale(view) < maximum);
        scroll(view, {0, -1000000});
        checkProjection(view);
        const float minimum = horizontalScale(view);
        QVERIFY(minimum < initial);
        scroll(view, {0, 120});
        QVERIFY(horizontalScale(view) > minimum);
    }

    void resizePreservesScale()
    {
        FixtureView view;
        view.resize(800, 400);
        scroll(view, {0, 240});
        checkProjection(view);
        const float scale = horizontalScale(view);
        view.resize(0, 400);
        QVERIFY(!view.frame());
        view.resize(400, 0);
        QVERIFY(!view.frame());
        view.resize(300, 700);
        checkProjection(view);
        QCOMPARE(horizontalScale(view), scale);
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

QTEST_MAIN(SpaceViewTest)
#include "space-view-test.moc"
