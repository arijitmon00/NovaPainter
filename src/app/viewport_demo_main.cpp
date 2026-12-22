#include "../ui/uv_editor_widget.h"
#include "../ui/uv_viewport_bridge.h"
#include "../ui/vulkan_uv_selection_bridge.h"
#include "../ui/vulkan_viewport_widget.h"

#include <QApplication>
#include <QAction>
#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QStatusBar>
#include <QToolBar>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QMainWindow mainWindow;
    mainWindow.setWindowTitle(QStringLiteral("Nova Painter — Viewport Preview"));
    mainWindow.resize(1440, 900);

    auto* viewport = new nova::ui::VulkanViewportWidget(&mainWindow);
    auto* uvEditor = new nova::ui::UvEditorWidget(&mainWindow);
    nova::ui::connect_uv_and_viewport(uvEditor, viewport);

    auto* splitter = new QSplitter(Qt::Horizontal, &mainWindow);
    splitter->addWidget(viewport);
    splitter->addWidget(uvEditor);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainWindow.setCentralWidget(splitter);

    auto* fileMenu = mainWindow.menuBar()->addMenu(QStringLiteral("&File"));
    auto* openAction = fileMenu->addAction(QStringLiteral("&Open Model..."));
    auto* viewMenu = mainWindow.menuBar()->addMenu(QStringLiteral("&View"));
    auto* fitAction = viewMenu->addAction(QStringLiteral("Fit 3D and UV views"));

    QObject::connect(openAction, &QAction::triggered, &mainWindow, [&]() {
        const QString path = QFileDialog::getOpenFileName(&mainWindow,
            QStringLiteral("Open 3D Model"), {},
            QStringLiteral("3D models (*.fbx *.obj *.gltf *.glb *.dae *.3ds);;All files (*.*)"));
        if (path.isEmpty()) return;
        nova::import::AssimpUvMesh mesh;
        if (!viewport->loadModelFile(path, &mesh)) {
            QMessageBox::critical(&mainWindow, QStringLiteral("Model import failed"),
                                  viewport->errorString());
            return;
        }
        uvEditor->setMesh(nova::ui::make_uv_editor_mesh(mesh));
        mainWindow.statusBar()->showMessage(
            QStringLiteral("Loaded %1 — %2 triangles, %3 UV charts")
                .arg(path).arg(mesh.indices.size() / 3U).arg(mesh.chart_count));
    });
    QObject::connect(fitAction, &QAction::triggered, &mainWindow, [&]() {
        viewport->fitToView();
        uvEditor->fitToView();
    });

    if (!viewport->isVulkanAvailable())
        mainWindow.statusBar()->showMessage(viewport->errorString());
    else
        mainWindow.statusBar()->showMessage(
            QStringLiteral("Right-drag: orbit | Middle-drag: pan | Wheel: zoom | Click face to select"));
    mainWindow.show();
    return app.exec();
}
