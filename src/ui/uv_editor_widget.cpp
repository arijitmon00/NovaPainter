#include "uv_editor_widget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QWheelEvent>
#include <algorithm>
#include <utility>

namespace nova::ui {

UvEditorWidget::UvEditorWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(260, 220);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
}

void UvEditorWidget::setMesh(UvEditorMesh mesh) {
    mesh_ = std::move(mesh);
    selected_triangle_ = -1;
    fitToView();
    update();
}

void UvEditorWidget::clearMesh() {
    mesh_ = {};
    selected_triangle_ = -1;
    zoom_ = 1.0;
    pan_ = {};
    update();
}

void UvEditorWidget::setSelectedTriangle(quint32 triangleIndex) {
    if (static_cast<quint64>(triangleIndex) * 3ULL + 2ULL >=
        static_cast<quint64>(mesh_.indices.size())) {
        selected_triangle_ = -1;
    } else {
        selected_triangle_ = static_cast<qint64>(triangleIndex);
    }
    update();
}

QRectF UvEditorWidget::uvCanvasRect() const {
    const double side = std::max(1.0, std::min(width(), height()) - 48.0);
    return QRectF((width() - side) * 0.5, (height() - side) * 0.5, side, side);
}

QPointF UvEditorWidget::uvToWidget(const QPointF& uv) const {
    const QRectF square = uvCanvasRect();
    return QPointF(square.left() + pan_.x() + uv.x() * square.width() * zoom_,
                   square.bottom() + pan_.y() - uv.y() * square.height() * zoom_);
}

void UvEditorWidget::fitToView() {
    zoom_ = 1.0;
    pan_ = {};
    update();
}

qint64 UvEditorWidget::triangleAt(const QPointF& point) const {
    for (qsizetype i = 0; i + 2 < mesh_.indices.size(); i += 3) {
        const auto a = mesh_.indices[i];
        const auto b = mesh_.indices[i + 1];
        const auto c = mesh_.indices[i + 2];
        if (a >= static_cast<std::uint32_t>(mesh_.uvs.size()) ||
            b >= static_cast<std::uint32_t>(mesh_.uvs.size()) ||
            c >= static_cast<std::uint32_t>(mesh_.uvs.size())) continue;
        QPolygonF triangle;
        triangle << uvToWidget(mesh_.uvs[static_cast<qsizetype>(a)])
                 << uvToWidget(mesh_.uvs[static_cast<qsizetype>(b)])
                 << uvToWidget(mesh_.uvs[static_cast<qsizetype>(c)]);
        if (triangle.containsPoint(point, Qt::OddEvenFill))
            return static_cast<qint64>(i / 3);
    }
    return -1;
}

void UvEditorWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(35, 37, 41));
    const QRectF tile = uvCanvasRect();
    painter.fillRect(tile, QColor(54, 56, 60));
    painter.setPen(QPen(QColor(83, 86, 91), 1));
    for (int i = 0; i <= 10; ++i) {
        const double t = i / 10.0;
        painter.drawLine(QPointF(tile.left() + t * tile.width(), tile.top()),
                         QPointF(tile.left() + t * tile.width(), tile.bottom()));
        painter.drawLine(QPointF(tile.left(), tile.top() + t * tile.height()),
                         QPointF(tile.right(), tile.top() + t * tile.height()));
    }
    painter.setPen(QPen(QColor(210, 210, 210), 1.5));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(tile);

    if (mesh_.indices.size() >= 3 && !mesh_.uvs.isEmpty()) {
        for (qsizetype i = 0; i + 2 < mesh_.indices.size(); i += 3) {
            const auto a = mesh_.indices[i];
            const auto b = mesh_.indices[i + 1];
            const auto c = mesh_.indices[i + 2];
            if (a >= static_cast<std::uint32_t>(mesh_.uvs.size()) ||
                b >= static_cast<std::uint32_t>(mesh_.uvs.size()) ||
                c >= static_cast<std::uint32_t>(mesh_.uvs.size())) continue;
            QPolygonF triangle;
            triangle << uvToWidget(mesh_.uvs[static_cast<qsizetype>(a)])
                     << uvToWidget(mesh_.uvs[static_cast<qsizetype>(b)])
                     << uvToWidget(mesh_.uvs[static_cast<qsizetype>(c)]);
            const bool selected = static_cast<qint64>(i / 3) == selected_triangle_;
            painter.setPen(QPen(selected ? QColor(255, 184, 64) : QColor(38, 205, 180),
                                selected ? 2.5 : 1.0));
            painter.setBrush(selected ? QColor(255, 184, 64, 100) : QColor(38, 205, 180, 35));
            painter.drawPolygon(triangle);
        }
    }
    painter.setPen(QColor(220, 220, 220));
    painter.drawText(QRect(8, height() - 25, width() - 16, 18),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("UV 0–1 | Wheel: zoom | Middle/right mouse: pan | Click: select face"));
}

void UvEditorWidget::wheelEvent(QWheelEvent* event) {
    const double factor = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    zoom_ = std::clamp(zoom_ * factor, 0.1, 32.0);
    update();
    event->accept();
}

void UvEditorWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        panning_ = true;
        last_mouse_ = event->position().toPoint();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        const qint64 hit = triangleAt(event->position());
        if (hit >= 0) {
            selected_triangle_ = hit;
            emit triangleSelected(static_cast<quint32>(hit));
            update();
        }
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void UvEditorWidget::mouseMoveEvent(QMouseEvent* event) {
    if (panning_) {
        const QPoint now = event->position().toPoint();
        pan_ += QPointF(now - last_mouse_);
        last_mouse_ = now;
        update();
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void UvEditorWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (panning_ && (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton)) {
        panning_ = false;
        unsetCursor();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

} // namespace nova::ui
