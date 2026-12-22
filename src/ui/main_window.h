#pragma once

#include <QMainWindow>

class QPlainTextEdit;
class QTreeWidget;
class QLabel;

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

    void createWorkspace();
    void createMenusAndToolbars();
    void openModel();
    void appendLog(const QString& message);
    void applyWorkspaceStyle();
};
} // namespace nova::ui
