#include "main_window.h"
#include "viewport_placeholder.h"\n#include "../render/vulkan_viewport.h"

#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QSlider>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>\n#include <QVersionNumber>

namespace {
QLabel *sectionTitle(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setStyleSheet("font-weight:600;color:#dce5ef;padding:5px;");
    return label;
}

void styleList(QListWidget *list)
{
    list->setStyleSheet(
        "QListWidget{background:#20252d;color:#dce5ef;border:0;}"
        "QListWidget::item{padding:9px;border-bottom:1px solid #303844;}"
        "QListWidget::item:selected{background:#285b91;}");
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Nova Painter  |  Professional 3D Texturing");
    resize(1440, 900);
    setMinimumSize(1000, 650);
    setStyleSheet(
        "QMainWindow,QWidget{background:#252a32;color:#dce5ef;}"
        "QMenuBar,QMenu,QToolBar{background:#1c2128;color:#e5edf5;}"
        "QMenuBar::item:selected,QMenu::item:selected{background:#315d88;}"
        "QToolButton{padding:6px;}"
        "QComboBox,QSlider{background:#303844;color:#e5edf5;}"
        "QDockWidget::title{background:#1c2128;padding:7px;font-weight:600;}"
        "QStatusBar{background:#191e24;color:#aebdca;}");

    auto *viewport = new ViewportPlaceholder(this);
    setCentralWidget(viewport);

    buildMenus();
    buildToolBar();
    buildDockPanels();

    statusBar()->showMessage(
        m_vulkanReady
            ? "Vulkan viewport active — animated cube test; mesh import and camera controls pending"
            : "Vulkan unavailable — showing fallback viewport", 0);
}

void MainWindow::buildMenus()
{
    const QStringList menus{"File", "Edit", "View", "Texture", "UV",
                            "Tools", "Render", "Window", "Help"};
    for (const QString &name : menus) {
        QMenu *menu = menuBar()->addMenu(name);
        if (name == "File") {
            menu->addAction("New Project");
            menu->addAction("Open Project");
            menu->addSeparator();
            menu->addAction("Save");
            menu->addAction("Save As");
            menu->addSeparator();
            menu->addAction("Exit", this, &QWidget::close);
        } else if (name == "UV") {
            menu->addAction("Unwrap");
            menu->addAction("Pack Islands");
            menu->addAction("Detect Overlaps");
        } else if (name == "Render") {
            menu->addAction("Viewport Settings");
            menu->addAction("Renderer status");
        }
    }
}

void MainWindow::buildToolBar()
{
    auto *bar = addToolBar("Paint Tools");
    bar->setMovable(false);
    bar->addAction("Select");
    bar->addAction("Paint");
    bar->addAction("Erase");
    bar->addAction("Fill");
    bar->addSeparator();

    auto *size = new QSlider(Qt::Horizontal, bar);
    size->setRange(1, 256);
    size->setValue(50);
    size->setFixedWidth(110);
    bar->addWidget(new QLabel(" Size ", bar));
    bar->addWidget(size);

    auto *flow = new QSlider(Qt::Horizontal, bar);
    flow->setRange(0, 100);
    flow->setValue(100);
    flow->setFixedWidth(90);
    bar->addWidget(new QLabel(" Flow ", bar));
    bar->addWidget(flow);

    auto *opacity = new QSlider(Qt::Horizontal, bar);
    opacity->setRange(0, 100);
    opacity->setValue(100);
    opacity->setFixedWidth(90);
    bar->addWidget(new QLabel(" Opacity ", bar));
    bar->addWidget(opacity);

    auto *roughness = new QSlider(Qt::Horizontal, bar);
    roughness->setRange(0, 100);
    roughness->setValue(50);
    roughness->setFixedWidth(90);
    bar->addWidget(new QLabel(" Roughness ", bar));
    bar->addWidget(roughness);
}

void MainWindow::buildDockPanels()
{
    auto *assetsDock = new QDockWidget("Assets  |  Materials  |  Textures", this);
    assetsDock->setObjectName("AssetsDock");
    assetsDock->setWidget(makeAssetShelf());
    addDockWidget(Qt::LeftDockWidgetArea, assetsDock);

    auto *uvDock = new QDockWidget("UV Editor", this);
    uvDock->setObjectName("UvEditorDock");
    uvDock->setWidget(makeUvEditor());
    addDockWidget(Qt::RightDockWidgetArea, uvDock);

    auto *layersDock = new QDockWidget("Layers  |  Channels  |  Properties", this);
    layersDock->setObjectName("LayersDock");
    layersDock->setWidget(makeLayerPanel());
    addDockWidget(Qt::RightDockWidgetArea, layersDock);
    tabifyDockWidget(uvDock, layersDock);
    uvDock->raise();

    auto *shelfDock = new QDockWidget("Shelf  |  Smart Materials  |  Brushes  |  Alphas", this);
    shelfDock->setObjectName("ShelfDock");
    auto *shelf = new QListWidget;
    shelf->setFlow(QListView::LeftToRight);
    shelf->setWrapping(false);
    shelf->setMaximumHeight(105);
    shelf->addItems({"Steel", "Aluminium", "Bronze", "Copper", "Gold",
                     "Iron", "Titanium", "Plastic", "Rubber", "Leather", "Wood", "Stone"});
    styleList(shelf);
    shelfDock->setWidget(shelf);
    addDockWidget(Qt::BottomDockWidgetArea, shelfDock);
}

QWidget *MainWindow::makeAssetShelf()
{
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    layout->addWidget(sectionTitle("ASSET LIBRARY", panel));
    auto *search = new QLabel("  Search assets…", panel);
    search->setStyleSheet("background:#303844;padding:9px;color:#9eacba;");
    layout->addWidget(search);

    auto *items = new QListWidget(panel);
    items->addItems({"Metal", "Plastic", "Leather", "Wood", "Stone",
                     "Concrete", "Fabric", "Gold", "Rust", "Paint", "Chrome", "Carbon"});
    styleList(items);
    layout->addWidget(items);
    return panel;
}

QWidget *MainWindow::makeUvEditor()
{
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    auto *canvas = new QLabel("UV layout preview\n\nImport a mesh and generate UVs to display islands here.", panel);
    canvas->setAlignment(Qt::AlignCenter);
    canvas->setMinimumHeight(260);
    canvas->setStyleSheet("background:#171c22;border:1px solid #46515e;color:#9eacba;");
    layout->addWidget(canvas);
    auto *actions = new QHBoxLayout;
    for (const QString &name : {"Move", "Scale", "Rotate", "Pack"})
        actions->addWidget(new QLabel(name, panel));
    layout->addLayout(actions);
    return panel;
}

QWidget *MainWindow::makeLayerPanel()
{
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    auto *layers = new QListWidget(panel);
    layers->addItems({"Paint Layer", "Dirt & Grunge", "Metal Wear", "Base Color"});
    styleList(layers);
    layout->addWidget(layers);
    auto *hint = new QLabel("Layer controls and PBR channel editing will be connected in the next phase.", panel);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#9eacba;padding:6px;");
    layout->addWidget(hint);
    return panel;
}
