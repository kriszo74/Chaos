// Created by GPT-6.3 Astra.
#pragma once

#include "emission.h"
#include "chaos/interaction/session.h"

#include <QColor>
#include <QImage>
#include <QList>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector3D>
#include <QWidget>

#include <optional>

class SourcePopup;
class ResolutionPopup;
class SessionDriver;

struct SpaceFrame
{
    QMatrix4x4 worldToView;
    QMatrix4x4 projection;
    QVector3D pointPositionWorld{0.0f, 0.0f, 0.0f};
    QVector3D lightPositionWorld{4.0f, 6.0f, 8.0f};
    bool shadowsEnabled = false;
    QColor background{3, 5, 12};
};

struct PreviewCircle
{
    QPointF center;
    double radius = 0.0;
};

class SpaceView : public QWidget
{
    Q_OBJECT

public:
    explicit SpaceView(QWidget *parent = nullptr);
    static QSize minimumPreviewViewSize() { return QSize(260, 432); }

    std::optional<SpaceFrame> frame() const;
    QList<PreviewCircle> previewCircles() const;
    qint64 simulationFrame() const { return sessionView_.snapshot.frame; }
    double av() const { return sessionView_.snapshot.av; }
    int resolution() const { return sessionView_.snapshot.resolution; }
    bool alternatingEnabled() const { return sessionView_.snapshot.alternating; }
    bool complementaryDisplayEnabled() const { return sessionView_.complementaryDisplay; }
    int chosenColorIndex() const { return chosenColorIndex_; }
    RunPhase phase() const { return sessionView_.snapshot.phase; }
    int complementaryColorIndex() const;
    QColor chosenColor() const;
    QColor complementaryColor() const;
    QColor jelenpontColor() const;
    void setAv(double value);
    void setResolution(int resolution);
    void setChosenColorIndex(int index);
    void selectColor(int index) { setChosenColorIndex(index); }
    void closeSourcePopup();
    void closeResolutionPopup();
    void attachSession(SessionDriver *driver);
    void publishSessionView(const chaos::interaction::FrameView &view);
    void presentSessionView(const chaos::interaction::FrameView &view,
                            const chaos::interaction::SessionEffects &effects);
    void applySessionEffects(const chaos::interaction::SessionEffects &effects);

signals:
    void framePainted();

protected:
    SessionDriver *attachedSessionDriver() const { return sessionDriver_; }
    bool event(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct ShellShading
    {
        QVector3D light;
        QColor color;
        QImage image;
    };

    void applySessionViewState(const chaos::interaction::FrameView &view);
    void openSourcePopup();
    QQuaternion currentOrientation() const;
    double currentLog2Zoom() const;
    chaos::interaction::HitTarget hitTargetAt(const QPointF &position) const;
    QPointF projectedPoint(const SpaceFrame &scene, const QVector3D &world) const;
    QPointF sourcePosition() const;
    bool sourceContains(const QPointF &position) const;
    QRect sourceTargetRect() const;
    QRect controlsRect() const;
    QRect sourceCloseRect() const;
    void clampPopup();
    QPoint placeResolutionPopup(const QPoint &anchor) const;
    QPoint clampResolutionPopupPosition(const QPoint &current) const;
    void openResolutionPopup(const QPoint &anchor);
    void setLastInteractedPopup(QWidget *popup);
    QWidget *popupContaining(QObject *watched) const;
    QWidget *popupAt(const QPoint &viewPoint) const;
    void closeBothPopups();
    bool focusNextPopupStop(bool forward, QWidget *eventTarget);
    int chosenColorIndex_ = 0;
    SourcePopup *popup_;
    ResolutionPopup *resolutionPopup_;
    QWidget *lastInteractedPopup_ = nullptr;
    std::optional<QPoint> pendingResolutionAnchor_;
    SessionDriver *sessionDriver_ = nullptr;
    chaos::interaction::FrameView sessionView_;
    QQuaternion shadingOrientation_;
    double shadingLog2Zoom_ = 0.0;
    double shadingAv_ = 0.0;
    QColor shadingColor_;
    QColor shadingComplementaryColor_;
    QList<ShellShading> shellShadings_;
};
