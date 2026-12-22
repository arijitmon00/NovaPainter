#include "main_window.h"
#include "../render/vulkan_viewport.h"
#include "../texture/texture_image.h"
#include "viewport_placeholder.h"

#include <QAction>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QSlider>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QVersionNumber>
#include <QWidget>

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
    setWindowTitle("Nova Painter | Professional 3D Texturing");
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

    m_vulkanInstance.setApiVersion(QVersionNumber(1, 3, 0));
    if (m_vulkanInstance.create()) {
        auto *viewport = new VulkanViewport;
        m_viewport = viewport;
        viewport->setVulkanInstance(&m_vulkanInstance);
        setCentralWidget(QWidget::createWindowContainer(viewport, this));
        m_vulkanReady = true;
    } else {
        setCentralWidget(new ViewportPlaceholder(this));
        m_vulkanReady = false;
    }

    buildMenus();
    buildToolBar();
    buildDockPanels();

    statusBar()->showMessage(
        m_vulkanReady
            ? "Vulkan 1.3 viewport | Drag to orbit, scroll to zoom"
            : "Vulkan unavailable | Showing fallback viewport", 0);
}

void MainWindow::buildMenus()
{
    const QStringList menus{"File", "Edit", "View", "Texture", "UV",
                            "Tools", "Render", "Window", "Help"};
    for (const QString &name : menus) {
        QMenu *menu = menuBar()->addMenu(name);
        if (name == "File") {
            menu->addAction("New Project");
#ifdef NOVA_WITH_MODEL_IMPORT
            QAction *openModel = menu->addAction("Import 3D Model...");
            connect(openModel, &QAction::triggered, this, [this]() {
                const QString path = QFileDialog::getOpenFileName(
                    this, "Import 3D Model", QString(),
                    "3D Models (*.obj *.fbx);;All Files (*)");
                if (path.isEmpty()) return;
                const auto loaded = nova::import::load_model_file(path.toStdString());
                if (!loaded.success) {
                    statusBar()->showMessage(
                        QString("Import failed: %1").arg(QString::fromStdString(loaded.error)), 8000);
                    return;
                }
                m_loadedModel = loaded.model;
                if (m_viewport) m_viewport->setModel(m_loadedModel);
                statusBar()->showMessage(
                    QString("Imported %1: %2 vertices, %3 triangles across %4 meshes. Mesh sent to Vulkan viewport.")
                        .arg(QFileInfo(path).fileName())
                        .arg(m_loadedModel.vertices.size())
                        .arg(m_loadedModel.indices.size() / 3)
                        .arg(m_loadedModel.mesh_count), 12000);
            });
#endif
            QAction *baseColor = menu->addAction("Import Base Color Texture...");
            connect(baseColor, &QAction::triggered, this, [this]() {
                const QString path = QFileDialog::getOpenFileName(
                    this, "Import Base Color Texture", QString(),
                    "Images (*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.webp);;All Files (*)");
                if (path.isEmpty()) return;
                const auto loaded = nova::texture::loadTextureImage(path, 8192);
                if (!loaded.success) {
                    statusBar()->showMessage(QString("Texture import failed: %1").arg(loaded.error), 8000);
                    return;
                }
                m_baseColorTexture = loaded.texture;
                statusBar()->showMessage(
                    QString("Base Color image decoded: %1 (%2 × %3, RGBA8). GPU viewport sampling is not connected yet.")
                        .arg(QFileInfo(path).fileName())
                        .arg(m_baseColorTexture.width)
                        .arg(m_baseColorTexture.height), 12000);
            });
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

    auto addControl = [bar](const QString &name, int maximum, int value, int width) {
        bar->addWidget(new QLabel(" " + name + " ", bar));
        auto *slider = new QSlider(Qt::Horizontal, bar);
        slider->setRange(0, maximum);
        slider->setValue(value);
        slider->setFixedWidth(width);
        bar->addWidget(slider);
        return slider;
    };
    addControl("Size", 256, 50, 100);
    addControl("Flow", 100, 100, 80);
    addControl("Opacity", 100, 100, 80);
    auto *metallic = addControl("Metal", 100, 0, 70);
    auto *roughness = addControl("Roughness", 100, 50, 80);
    if (m_viewport) {
        auto updateMaterial = [this, metallic, roughness]() {
            m_viewport->setMaterial(float(metallic->value()) / 100.0f,
                                    float(roughness->value()) / 100.0f);
        };
        connect(metallic, &QSlider::valueChanged, this, [updateMaterial](int) { updateMaterial(); });
        connect(roughness, &QSlider::valueChanged, this, [updateMaterial](int) { updateMaterial(); });
        updateMaterial();
    }
}

void MainWindow::buildDockPanels()
{
    auto *assetsDock = new QDockWidget("Assets | Materials | Textures", this);
    assetsDock->setObjectName("AssetsDock");
    assetsDock->setWidget(makeAssetShelf());
    addDockWidget(Qt::LeftDockWidgetArea, assetsDock);

    auto *uvDock = new QDockWidget("UV Editor", this);
    uvDock->setObjectName("UvEditorDock");
    uvDock->setWidget(makeUvEditor());
    addDockWidget(Qt::RightDockWidgetArea, uvDock);

    auto *layersDock = new QDockWidget("Layers | Channels | Properties", this);
    layersDock->setObjectName("LayersDock");
    layersDock->setWidget(makeLayerPanel());
    addDockWidget(Qt::RightDockWidgetArea, layersDock);
    tabifyDockWidget(uvDock, layersDock);
    uvDock->raise();

    auto *shelfDock = new QDockWidget("Shelf | Smart Materials | Brushes | Alphas", this);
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
    auto *search = new QLabel("Search assets...", panel);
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
    auto *canvas = new QLabel(
        "UV layout preview\\n\\nImport a mesh and generate UVs to display islands here.", panel);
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
    auto *hint = new QLabel(
        "Layer controls and PBR channel editing will be connected in the next phase.", panel);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#9eacba;padding:6px;");
    layout->addWidget(hint);
    return panel;
}
