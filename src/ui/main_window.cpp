#include "main_window.h"

#include "uv_editor_widget.h"
#include "uv_viewport_bridge.h"
#include "vulkan_viewport_widget.h"

#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFileDialog>
#include <QFormLayout>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

namespace nova::ui {
namespace {
QDockWidget* makeDock(const QString& title, QWidget* content, QMainWindow* parent) {
    auto* dock = new QDockWidget(title, parent);
    dock->setObjectName(title.toLower().replace(' ', '_'));
    dock->setWidget(content);
    dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    return dock;
}

QTreeWidget* makeTree(const QStringList& columns, QWidget* parent) {
    auto* tree = new QTreeWidget(parent);
    tree->setColumnCount(columns.size());
    tree->setHeaderLabels(columns);
    tree->setRootIsDecorated(true);
    tree->setAlternatingRowColors(true);
    return tree;
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Nova Painter"));
    resize(1600, 980);
    createWorkspace();
    createMenusAndToolbars();
    applyWorkspaceStyle();
    statusBar()->showMessage(QStringLiteral("Ready — open a model to begin"));
    appendLog(QStringLiteral("Nova Painter workspace started."));
    appendLog(QStringLiteral("Viewport and UV editor are connected. GPU texture painting is not available yet."));
}

void MainWindow::createWorkspace() {
    viewport_ = new VulkanViewportWidget(this);
    uv_editor_ = new UvEditorWidget(this);
    connect_uv_and_viewport(uv_editor_, viewport_);

    auto* view_splitter = new QSplitter(Qt::Horizontal, this);
    view_splitter->setObjectName(QStringLiteral("mainViewSplitter"));
    view_splitter->addWidget(viewport_);
    view_splitter->addWidget(uv_editor_);
    view_splitter->setStretchFactor(0, 3);
    view_splitter->setStretchFactor(1, 2);
    view_splitter->setSizes({900, 600});
    setCentralWidget(view_splitter);

    auto* assets = new QWidget(this);
    auto* assets_layout = new QVBoxLayout(assets);
    assets_layout->setContentsMargins(8, 8, 8, 8);
    auto* asset_search = new QLabel(QStringLiteral("PROJECT ASSETS"), assets);
    asset_search->setObjectName(QStringLiteral("panelHeading"));
    assets_layout->addWidget(asset_search);
    auto* asset_filter = new QListWidget(assets);
    asset_filter->addItems({QStringLiteral("Models"), QStringLiteral("Materials"),
                            QStringLiteral("Textures"), QStringLiteral("Brushes"),
                            QStringLiteral("Environments")});
    asset_filter->setMaximumHeight(142);
    assets_layout->addWidget(asset_filter);
    asset_tree_ = makeTree({QStringLiteral("Asset")}, assets);
    auto* models = new QTreeWidgetItem(asset_tree_, {QStringLiteral("Models")});
    models->addChild(new QTreeWidgetItem({QStringLiteral("Open a model to see it here")}));
    asset_tree_->expandAll();
    assets_layout->addWidget(asset_tree_, 1);
    auto* import_button = new QPushButton(QStringLiteral("+ Import Model"), assets);
    assets_layout->addWidget(import_button);
    connect(import_button, &QPushButton::clicked, this, &MainWindow::openModel);
    auto* asset_dock = makeDock(QStringLiteral("Assets"), assets, this);
    addDockWidget(Qt::LeftDockWidgetArea, asset_dock);
    asset_dock->setMinimumWidth(220);

    auto* right_tabs = new QTabWidget(this);
    auto* layers_page = new QWidget(right_tabs);
    auto* layers_layout = new QVBoxLayout(layers_page);
    layers_layout->setContentsMargins(6, 6, 6, 6);
    auto* layer_heading = new QLabel(QStringLiteral("TEXTURE SET: Default"), layers_page);
    layer_heading->setObjectName(QStringLiteral("panelHeading"));
    layers_layout->addWidget(layer_heading);
    layer_tree_ = makeTree({QStringLiteral("Layer"), QStringLiteral("Type")}, layers_page);
    auto* base = new QTreeWidgetItem(layer_tree_, {QStringLiteral("Base Color"), QStringLiteral("Channel")});
    base->setExpanded(true);
    base->addChild(new QTreeWidgetItem({QStringLiteral("Paint Layer 1"), QStringLiteral("Paint")}));
    auto* rough = new QTreeWidgetItem(layer_tree_, {QStringLiteral("Roughness"), QStringLiteral("Channel")});
    rough->addChild(new QTreeWidgetItem({QStringLiteral("Fill Layer 1"), QStringLiteral("Fill")}));
    new QTreeWidgetItem(layer_tree_, {QStringLiteral("Metallic"), QStringLiteral("Channel")});
    new QTreeWidgetItem(layer_tree_, {QStringLiteral("Normal"), QStringLiteral("Channel")});
    layer_tree_->expandAll();
    layers_layout->addWidget(layer_tree_, 1);
    auto* layer_buttons = new QHBoxLayout;
    for (const QString& label : {QStringLiteral("+ Paint"), QStringLiteral("+ Fill"),
                                 QStringLiteral("+ Folder"), QStringLiteral("Mask")}) {
        auto* button = new QPushButton(label, layers_page);
        button->setEnabled(false);
        layer_buttons->addWidget(button);
    }
    layers_layout->addLayout(layer_buttons);

    auto* properties_page = new QWidget(right_tabs);
    auto* properties_layout = new QVBoxLayout(properties_page);
    properties_layout->setContentsMargins(10, 10, 10, 10);
    auto* properties_heading = new QLabel(QStringLiteral("TOOL PROPERTIES"), properties_page);
    properties_heading->setObjectName(QStringLiteral("panelHeading"));
    properties_layout->addWidget(properties_heading);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Tool"), new QLabel(QStringLiteral("Brush (preview)"), properties_page));
    form->addRow(QStringLiteral("Size"), new QLabel(QStringLiteral("25 px"), properties_page));
    form->addRow(QStringLiteral("Opacity"), new QLabel(QStringLiteral("100%"), properties_page));
    form->addRow(QStringLiteral("Flow"), new QLabel(QStringLiteral("100%"), properties_page));
    form->addRow(QStringLiteral("Hardness"), new QLabel(QStringLiteral("80%"), properties_page));
    properties_layout->addLayout(form);
    properties_layout->addStretch();
    auto* note = new QLabel(QStringLiteral("Brush controls are a UI preview. The paint engine is not yet connected to this panel."), properties_page);
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("mutedText"));
    properties_layout->addWidget(note);
    right_tabs->addTab(layers_page, QStringLiteral("Layers"));
    right_tabs->addTab(properties_page, QStringLiteral("Properties"));
    auto* right_dock = makeDock(QStringLiteral("Layers & Properties"), right_tabs, this);
    addDockWidget(Qt::RightDockWidgetArea, right_dock);
    right_dock->setMinimumWidth(270);

    auto* log_container = new QWidget(this);
    auto* log_layout = new QVBoxLayout(log_container);
    log_layout->setContentsMargins(6, 6, 6, 6);
    log_view_ = new QPlainTextEdit(log_container);
    log_view_->setReadOnly(true);
    log_view_->setMaximumBlockCount(300);
    log_layout->addWidget(log_view_);
    auto* log_dock = makeDock(QStringLiteral("Log"), log_container, this);
    addDockWidget(Qt::BottomDockWidgetArea, log_dock);
    log_dock->setMaximumHeight(170);

    auto* status = new QWidget(this);
    auto* status_layout = new QHBoxLayout(status);
    status_layout->setContentsMargins(8, 2, 8, 2);
    status_label_ = new QLabel(QStringLiteral("No model loaded"), status);
    status_layout->addWidget(status_label_);
    status_layout->addStretch();
    status_layout->addWidget(new QLabel(QStringLiteral("Nova Painter • Development Preview"), status));
    statusBar()->addPermanentWidget(status, 1);

    if (!viewport_->isVulkanAvailable()) {
        statusBar()->showMessage(viewport_->errorString());
        appendLog(QStringLiteral("Vulkan viewport unavailable: %1").arg(viewport_->errorString()));
    }
}

void MainWindow::createMenusAndToolbars() {
    auto* file_menu = menuBar()->addMenu(QStringLiteral("&File"));
    auto* open_action = file_menu->addAction(QStringLiteral("&Import Model..."));
    open_action->setShortcut(QKeySequence::Open);
    connect(open_action, &QAction::triggered, this, &MainWindow::openModel);
    file_menu->addSeparator();
    auto* exit_action = file_menu->addAction(QStringLiteral("E&xit"));
    exit_action->setShortcut(QKeySequence::Quit);
    connect(exit_action, &QAction::triggered, this, &QWidget::close);

    auto* edit_menu = menuBar()->addMenu(QStringLiteral("&Edit"));
    edit_menu->addAction(QStringLiteral("Undo"))->setEnabled(false);
    edit_menu->addAction(QStringLiteral("Redo"))->setEnabled(false);
    auto* view_menu = menuBar()->addMenu(QStringLiteral("&View"));
    auto* fit_action = view_menu->addAction(QStringLiteral("Fit 3D and UV Views"));
    fit_action->setShortcut(QKeySequence(QStringLiteral("F")));
    connect(fit_action, &QAction::triggered, this, [this] {
        viewport_->fitToView();
        uv_editor_->fitToView();
    });
    view_menu->addSeparator();
    for (auto* dock : findChildren<QDockWidget*>())
        view_menu->addAction(dock->toggleViewAction());
    auto* help_menu = menuBar()->addMenu(QStringLiteral("&Help"));
    auto* about_action = help_menu->addAction(QStringLiteral("About Nova Painter"));
    connect(about_action, &QAction::triggered, this, [this] {
        QMessageBox::about(this, QStringLiteral("About Nova Painter"),
            QStringLiteral("Nova Painter is an in-development 3D texturing application.\n\nThis preview includes model import, a Vulkan viewport, UV editing and synchronized face selection."));
    });

    auto* toolbar = addToolBar(QStringLiteral("Main Tools"));
    toolbar->setMovable(false);
    toolbar->addAction(open_action);
    toolbar->addAction(fit_action);
    toolbar->addSeparator();
    for (const QString& tool : {QStringLiteral("Select"), QStringLiteral("Brush"),
                                QStringLiteral("Eraser"), QStringLiteral("Fill")}) {
        auto* action = toolbar->addAction(tool);
        action->setCheckable(true);
        action->setEnabled(tool == QStringLiteral("Select"));
        if (tool == QStringLiteral("Select")) action->setChecked(true);
    }
}

void MainWindow::openModel() {
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Import 3D Model"), {},
        QStringLiteral("3D models (*.fbx *.obj *.gltf *.glb *.dae *.3ds);;All files (*.*)"));
    if (path.isEmpty()) return;
    import::AssimpUvMesh mesh;
    if (!viewport_->loadModelFile(path, &mesh)) {
        QMessageBox::critical(this, QStringLiteral("Model import failed"), viewport_->errorString());
        appendLog(QStringLiteral("Import failed: %1").arg(viewport_->errorString()));
        return;
    }
    uv_editor_->setMesh(make_uv_editor_mesh(mesh));
    const QString file_name = QFileInfo(path).fileName();
    status_label_->setText(QStringLiteral("%1 • %2 triangles • %3 UV charts")
        .arg(file_name).arg(mesh.indices.size() / 3U).arg(mesh.chart_count));
    statusBar()->showMessage(QStringLiteral("Imported %1").arg(file_name), 5000);
    appendLog(QStringLiteral("Imported %1 (%2 triangles, %3 UV charts)")
        .arg(file_name).arg(mesh.indices.size() / 3U).arg(mesh.chart_count));
    auto* item = new QTreeWidgetItem({file_name});
    asset_tree_->topLevelItem(0)->addChild(item);
    asset_tree_->expandAll();
}

void MainWindow::appendLog(const QString& message) {
    if (log_view_) log_view_->appendPlainText(message);
}

void MainWindow::applyWorkspaceStyle() {
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #25282d; color: #d8dce2; }"
        "QMenuBar, QMenu, QToolBar { background: #30343a; color: #e4e7eb; border: 0; }"
        "QMenuBar::item:selected, QMenu::item:selected { background: #087f78; }"
        "QDockWidget { color: #e2e6eb; font-weight: 600; }"
        "QDockWidget::title { background: #30343a; padding: 7px; }"
        "QTreeWidget, QListWidget, QPlainTextEdit { background: #1c1f23; border: 1px solid #3b4149; alternate-background-color: #252a30; }"
        "QTreeWidget::item:selected, QListWidget::item:selected { background: #087f78; }"
        "QPushButton { background: #3a4149; border: 1px solid #4a535d; border-radius: 3px; padding: 5px 8px; }"
        "QPushButton:hover { background: #4a555f; }"
        "QPushButton:disabled { color: #777e87; }"
        "QTabBar::tab { background: #30343a; padding: 7px 14px; }"
        "QTabBar::tab:selected { background: #087f78; }"
        "QLabel#panelHeading { color: #54c7bd; font-weight: 700; padding: 5px 0; }"
        "QLabel#mutedText { color: #9ba3ad; }"
        "QStatusBar { background: #171a1e; color: #aeb6c0; }"
    ));
}
} // namespace nova::ui
