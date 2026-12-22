#pragma once
#include <QMainWindow>
#include <QPointF>
#include <QVector>
#include "../painting/paint_canvas.h"
#include "../material/material_stack.h"
#include <vector>

class QPlainTextEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QLabel;
class QDoubleSpinBox;
class QPushButton;
class QToolButton;

namespace nova::ui {
class UvEditorWidget;
class VulkanViewportWidget;
class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private:
    VulkanViewportWidget* viewport_{};
    UvEditorWidget* uv_editor_{};
    QTreeWidget* asset_tree_{};
    QTreeWidget* layer_tree_{};
    QPlainTextEdit* log_view_{};
    QLabel* status_label_{};
    QDoubleSpinBox* brush_size_{};
    QDoubleSpinBox* brush_opacity_{};
    QDoubleSpinBox* brush_flow_{};
    QDoubleSpinBox* brush_hardness_{};
    QPushButton* color_button_{};
    nova::painting::PaintColor brush_color_{0.12F,0.72F,0.62F,1.0F};
    nova::painting::BrushSettings brush_settings_{};
    nova::material::MaterialStack material_stack_;
    std::vector<nova::painting::PaintCanvas> paint_layers_;
    std::size_t active_layer_{0};
    bool paint_mode_{false};
    void createWorkspace();
    void createMenusAndToolbars();
    void openModel();
    void addPaintLayer();
    void selectLayer(QTreeWidgetItem* current);
    void applyPaintStroke(const QVector<QPointF>& points);
    void refreshPaintPreview();
    void appendLog(const QString& message);
    void applyWorkspaceStyle();
};
} // namespace nova::ui
