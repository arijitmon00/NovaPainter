#pragma once
#include "viewport_mesh_data.h"
#include <QVulkanWindow>
#include <QMatrix4x4>
#include <QPoint>
#include <QPointF>
#include <QVector3D>
#include <cstdint>
#include <mutex>

namespace nova::ui {
class VulkanViewportWindow final : public QVulkanWindow {
    Q_OBJECT
public:
    explicit VulkanViewportWindow(QWindow* parent = nullptr);
    QVulkanWindowRenderer* createRenderer() override;

    void setMesh(ViewportMeshData mesh);
    bool meshForRevision(std::uint64_t lastRevision, ViewportMeshData& output) const;
    std::int64_t selectedTriangle() const;
    void setSelectedTriangle(std::int64_t triangle);
    QMatrix4x4 viewProjectionMatrix() const;
    void fitToView();

signals:
    void triangleSelected(quint32 triangleIndex);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    mutable std::mutex mesh_mutex_;
    ViewportMeshData mesh_;
    QVector3D target_{0.0F, 0.0F, 0.0F};
    float yaw_degrees_{35.0F};
    float pitch_degrees_{22.0F};
    float distance_{4.0F};
    QPoint last_mouse_{};
    QPoint press_mouse_{};
    bool orbiting_{false};
    bool panning_{false};
    bool left_pressed_{false};

    QVector3D cameraPosition() const;
    void panByPixels(const QPoint& delta);
    void pickTriangle(const QPointF& position);
};
} // namespace nova::ui
