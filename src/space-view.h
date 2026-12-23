// Created by GPT-6.3 Astra.
#pragma once

#include <QColor>
#include <QImage>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector3D>
#include <QWidget>

#include <optional>

struct SpaceFrame
{
    QMatrix4x4 worldToView;
    QMatrix4x4 projection;
    static constexpr QVector3D pointPositionWorld{0.0f, 0.0f, 0.0f};
    QVector3D lightPositionWorld{4.0f, 6.0f, 8.0f};
    bool shadowsEnabled = false;
    QColor background{3, 5, 12};
};

class SpaceView : public QWidget
{
    Q_OBJECT

public:
    using QWidget::QWidget;

    std::optional<SpaceFrame> frame() const;
    qint64 simulationFrame() const { return simulationFrame_; }
    void setSimulationFrame(qint64 frame);

signals:
    void framePainted();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QQuaternion orientation_;
    std::optional<QPointF> dragPosition_;
    double log2Zoom_ = 0.0;
    qint64 simulationFrame_ = 0;
    QVector3D shellLight_;
    QImage shellSurface_;
};
