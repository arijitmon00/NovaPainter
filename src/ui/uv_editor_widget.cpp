#include "uv_editor_widget.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QWheelEvent>
#include <algorithm>
#include <utility>

namespace nova::ui {
UvEditorWidget::UvEditorWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(260, 220); setMouseTracking(true); setFocusPolicy(Qt::StrongFocus);
}
void UvEditorWidget::setMesh(UvEditorMesh mesh) { mesh_=std::move(mesh); selected_triangle_=-1; fitToView(); update(); }
void UvEditorWidget::clearMesh() { mesh_={}; selected_triangle_=-1; zoom_=1.0; pan_={}; update(); }
void UvEditorWidget::setSelectedTriangle(quint32 index) {
    selected_triangle_ = (static_cast<quint64>(index)*3ULL+2ULL < static_cast<quint64>(mesh_.indices.size())) ? static_cast<qint64>(index) : -1;
    update();
}
void UvEditorWidget::setPaintMode(bool enabled) { paint_mode_=enabled; setCursor(enabled?Qt::CrossCursor:Qt::ArrowCursor); }
void UvEditorWidget::setPaintPreview(const QImage& image) { paint_preview_=image; update(); }
QRectF UvEditorWidget::uvCanvasRect() const {
    const double side=std::max(1.0,std::min(width(),height())-48.0);
    return QRectF((width()-side)*0.5,(height()-side)*0.5,side,side);
}
QPointF UvEditorWidget::uvToWidget(const QPointF& uv) const {
    const QRectF r=uvCanvasRect();
    return {r.left()+pan_.x()+uv.x()*r.width()*zoom_,r.bottom()+pan_.y()-uv.y()*r.height()*zoom_};
}
QPointF UvEditorWidget::widgetToUv(const QPointF& p) const {
    const QRectF r=uvCanvasRect();
    return {(p.x()-r.left()-pan_.x())/(r.width()*zoom_),1.0-(p.y()-r.top()-pan_.y())/(r.height()*zoom_)};
}
void UvEditorWidget::fitToView() { zoom_=1.0; pan_={}; update(); }
qint64 UvEditorWidget::triangleAt(const QPointF& point) const {
    for(qsizetype i=0;i+2<mesh_.indices.size();i+=3) {
        const auto a=mesh_.indices[i],b=mesh_.indices[i+1],c=mesh_.indices[i+2];
        if(a>=static_cast<std::uint32_t>(mesh_.uvs.size())||b>=static_cast<std::uint32_t>(mesh_.uvs.size())||c>=static_cast<std::uint32_t>(mesh_.uvs.size())) continue;
        QPolygonF t; t<<uvToWidget(mesh_.uvs[a])<<uvToWidget(mesh_.uvs[b])<<uvToWidget(mesh_.uvs[c]);
        if(t.containsPoint(point,Qt::OddEvenFill)) return static_cast<qint64>(i/3);
    }
    return -1;
}
void UvEditorWidget::paintEvent(QPaintEvent*) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing,true);
    p.fillRect(rect(),QColor(35,37,41));
    const QRectF tile=uvCanvasRect(); p.fillRect(tile,QColor(54,56,60));
    if(!paint_preview_.isNull()) {
        p.save(); p.setOpacity(0.9); p.drawImage(tile,paint_preview_); p.restore();
    }
    p.setPen(QPen(QColor(83,86,91),1));
    for(int i=0;i<=10;++i){const double t=i/10.0;p.drawLine(QPointF(tile.left()+t*tile.width(),tile.top()),QPointF(tile.left()+t*tile.width(),tile.bottom()));p.drawLine(QPointF(tile.left(),tile.top()+t*tile.height()),QPointF(tile.right(),tile.top()+t*tile.height()));}
    p.setPen(QPen(QColor(210,210,210),1.5));p.setBrush(Qt::NoBrush);p.drawRect(tile);
    if(mesh_.indices.size()>=3&&!mesh_.uvs.isEmpty()) for(qsizetype i=0;i+2<mesh_.indices.size();i+=3) {
        const auto a=mesh_.indices[i],b=mesh_.indices[i+1],c=mesh_.indices[i+2];
        if(a>=static_cast<std::uint32_t>(mesh_.uvs.size())||b>=static_cast<std::uint32_t>(mesh_.uvs.size())||c>=static_cast<std::uint32_t>(mesh_.uvs.size())) continue;
        QPolygonF t;t<<uvToWidget(mesh_.uvs[a])<<uvToWidget(mesh_.uvs[b])<<uvToWidget(mesh_.uvs[c]);
        const bool selected=static_cast<qint64>(i/3)==selected_triangle_;
        p.setPen(QPen(selected?QColor(255,184,64):QColor(38,205,180),selected?2.5:1.0));
        p.setBrush(selected?QColor(255,184,64,65):Qt::NoBrush);p.drawPolygon(t);
    }
    if(painting_&&active_stroke_.size()>1){p.setPen(QPen(QColor(255,255,255,180),1.5,Qt::DashLine));QPolygonF line;for(const auto& uv:active_stroke_)line<<uvToWidget(uv);p.drawPolyline(line);}
    p.setPen(QColor(220,220,220));
    p.drawText(QRect(8,height()-25,width()-16,18),Qt::AlignLeft|Qt::AlignVCenter,
        paint_mode_?QStringLiteral("PAINT MODE | Left-drag: paint | Wheel: zoom | Middle/right: pan"):
                    QStringLiteral("UV 0–1 | Wheel: zoom | Middle/right: pan | Click: select face"));
}
void UvEditorWidget::wheelEvent(QWheelEvent* e){zoom_=std::clamp(zoom_*(e->angleDelta().y()>0?1.15:1.0/1.15),0.1,32.0);update();e->accept();}
void UvEditorWidget::mousePressEvent(QMouseEvent* e){
    if(e->button()==Qt::MiddleButton||e->button()==Qt::RightButton){panning_=true;last_mouse_=e->position().toPoint();setCursor(Qt::ClosedHandCursor);e->accept();return;}
    if(e->button()==Qt::LeftButton&&paint_mode_){const QPointF uv=widgetToUv(e->position());if(uv.x()>=0&&uv.x()<=1&&uv.y()>=0&&uv.y()<=1){painting_=true;active_stroke_={uv};update();}e->accept();return;}
    if(e->button()==Qt::LeftButton){const qint64 hit=triangleAt(e->position());if(hit>=0){selected_triangle_=hit;emit triangleSelected(static_cast<quint32>(hit));update();}e->accept();return;}
    QWidget::mousePressEvent(e);
}
void UvEditorWidget::mouseMoveEvent(QMouseEvent* e){
    if(panning_){const QPoint now=e->position().toPoint();pan_+=QPointF(now-last_mouse_);last_mouse_=now;update();e->accept();return;}
    if(painting_){const QPointF uv=widgetToUv(e->position());if(uv.x()>=0&&uv.x()<=1&&uv.y()>=0&&uv.y()<=1)active_stroke_.push_back(uv);update();e->accept();return;}
    QWidget::mouseMoveEvent(e);
}
void UvEditorWidget::mouseReleaseEvent(QMouseEvent* e){
    if(panning_&&(e->button()==Qt::MiddleButton||e->button()==Qt::RightButton)){panning_=false;setCursor(paint_mode_?Qt::CrossCursor:Qt::ArrowCursor);e->accept();return;}
    if(painting_&&e->button()==Qt::LeftButton){painting_=false;if(!active_stroke_.isEmpty())emit paintStrokeFinished(active_stroke_);active_stroke_.clear();update();e->accept();return;}
    QWidget::mouseReleaseEvent(e);
}
} // namespace nova::ui
