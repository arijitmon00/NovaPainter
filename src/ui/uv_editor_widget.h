#pragma once

#include <QWidget>
#include <QImage>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <cstdint>

namespace nova::ui {
struct UvEditorMesh { QVector<QPointF> uvs; QVector<std::uint32_t> indices; };

class UvEditorWidget final : public QWidget {
    Q_OBJECT
public:
    explicit UvEditorWidget(QWidget* parent = nullptr);
    void setMesh(UvEditorMesh mesh);
    void clearMesh();
    void fitToView();
    void setPaintMode(bool enabled);
    void setPaintPreview(const QImage& image);

public slots:
    void setSelectedTriangle(quint32 triangleIndex);

signals:
    void triangleSelected(quint32 triangleIndex);
    void paintStrokeFinished(const QVector<QPointF>& normalizedUvPoints);

protected:
    void paintEvent(QPaintEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    UvEditorMesh mesh_;
    QImage paint_preview_;
    QVector<QPointF> active_stroke_;
    double zoom_{1.0};
    QPointF pan_{};
    QPoint last_mouse_{};
    bool panning_{false};
    bool painting_{false};
    bool paint_mode_{false};
    qint64 selected_triangle_{-1};
    QRectF uvCanvasRect() const;
    QPointF uvToWidget(const QPointF& uv) const;
    QPointF widgetToUv(const QPointF& point) const;
    qint64 triangleAt(const QPointF& point) const;
};
} // namespace nova::ui
