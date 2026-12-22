#include "main_window.h"
#include "uv_editor_widget.h"
#include "uv_viewport_bridge.h"
#include "vulkan_viewport_widget.h"
#include <QAction>
#include <QApplication>
#include <QColorDialog>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QToolBar>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>

namespace nova::ui {
namespace {
QDockWidget* makeDock(const QString& title,QWidget* content,QMainWindow* parent){
 auto* dock=new QDockWidget(title,parent);dock->setObjectName(title.toLower().replace(' ','_'));dock->setWidget(content);
 dock->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable);return dock;
}
QTreeWidget* makeTree(const QStringList& columns,QWidget* parent){
 auto* tree=new QTreeWidget(parent);tree->setColumnCount(columns.size());tree->setHeaderLabels(columns);tree->setAlternatingRowColors(true);return tree;
}
QDoubleSpinBox* makePercentSpin(QWidget* parent,double value){
 auto* spin=new QDoubleSpinBox(parent);spin->setRange(0.0,100.0);spin->setDecimals(0);spin->setSuffix("%");spin->setValue(value);return spin;
}
}
MainWindow::MainWindow(QWidget* parent):QMainWindow(parent){
 setWindowTitle(QStringLiteral("Nova Painter"));resize(1600,980);createWorkspace();createMenusAndToolbars();applyWorkspaceStyle();
 statusBar()->showMessage(QStringLiteral("Ready — import a model, add a paint layer, then choose Brush"));
 appendLog(QStringLiteral("Nova Painter workspace started. CPU UV texture painting is enabled; Vulkan GPU painting is not yet connected."));
}
void MainWindow::createWorkspace(){
 viewport_=new VulkanViewportWidget(this);uv_editor_=new UvEditorWidget(this);connect_uv_and_viewport(uv_editor_,viewport_);
 connect(uv_editor_,&UvEditorWidget::paintStrokeFinished,this,&MainWindow::applyPaintStroke);
 auto* splitter=new QSplitter(Qt::Horizontal,this);splitter->addWidget(viewport_);splitter->addWidget(uv_editor_);splitter->setStretchFactor(0,3);splitter->setStretchFactor(1,2);setCentralWidget(splitter);

 auto* assets=new QWidget(this);auto* al=new QVBoxLayout(assets);al->setContentsMargins(8,8,8,8);
 auto* heading=new QLabel(QStringLiteral("PROJECT ASSETS"),assets);heading->setObjectName("panelHeading");al->addWidget(heading);
 auto* filters=new QListWidget(assets);filters->addItems({QStringLiteral("Models"),QStringLiteral("Materials"),QStringLiteral("Textures"),QStringLiteral("Brushes"),QStringLiteral("Environments")});filters->setMaximumHeight(142);al->addWidget(filters);
 asset_tree_=makeTree({QStringLiteral("Asset")},assets);auto* models=new QTreeWidgetItem(asset_tree_,{QStringLiteral("Models")});models->addChild(new QTreeWidgetItem({QStringLiteral("No model imported")}));asset_tree_->expandAll();al->addWidget(asset_tree_,1);
 auto* import_button=new QPushButton(QStringLiteral("+ Import Model"),assets);al->addWidget(import_button);connect(import_button,&QPushButton::clicked,this,&MainWindow::openModel);
 auto* asset_dock=makeDock(QStringLiteral("Assets"),assets,this);addDockWidget(Qt::LeftDockWidgetArea,asset_dock);asset_dock->setMinimumWidth(220);

 auto* tabs=new QTabWidget(this);auto* layers_page=new QWidget(tabs);auto* ll=new QVBoxLayout(layers_page);ll->setContentsMargins(6,6,6,6);
 auto* lh=new QLabel(QStringLiteral("TEXTURE SET: Default"),layers_page);lh->setObjectName("panelHeading");ll->addWidget(lh);
 layer_tree_=makeTree({QStringLiteral("Layer"),QStringLiteral("Type")},layers_page);ll->addWidget(layer_tree_,1);connect(layer_tree_,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem* current,QTreeWidgetItem*){if(!current)return;const auto index=current->data(0,Qt::UserRole);if(index.isValid()){const auto i=static_cast<std::size_t>(index.toULongLong());if(i<paint_layers_.size()){active_layer_=i;refreshPaintPreview();}}});
 auto* buttons=new QHBoxLayout;auto* add_paint=new QPushButton(QStringLiteral("+ Paint Layer"),layers_page);buttons->addWidget(add_paint);connect(add_paint,&QPushButton::clicked,this,&MainWindow::addPaintLayer);
 auto* add_fill=new QPushButton(QStringLiteral("+ Fill"),layers_page);add_fill->setEnabled(false);buttons->addWidget(add_fill);ll->addLayout(buttons);
 auto* props=new QWidget(tabs);auto* pl=new QVBoxLayout(props);pl->setContentsMargins(10,10,10,10);
 auto* ph=new QLabel(QStringLiteral("BRUSH PROPERTIES"),props);ph->setObjectName("panelHeading");pl->addWidget(ph);
 auto* form=new QFormLayout;
 brush_size_=new QDoubleSpinBox(props);brush_size_->setRange(1,512);brush_size_->setSuffix(QStringLiteral(" px"));brush_size_->setValue(brush_settings_.diameter);
 brush_opacity_=makePercentSpin(props,100);brush_flow_=makePercentSpin(props,100);brush_hardness_=makePercentSpin(props,80);
 form->addRow(QStringLiteral("Size"),brush_size_);form->addRow(QStringLiteral("Opacity"),brush_opacity_);form->addRow(QStringLiteral("Flow"),brush_flow_);form->addRow(QStringLiteral("Hardness"),brush_hardness_);
 pl->addLayout(form);color_button_=new QPushButton(QStringLiteral("Brush Color"),props);color_button_->setStyleSheet(QStringLiteral("background:#1fb89e;color:#101418;font-weight:600;"));pl->addWidget(color_button_);
 connect(color_button_,&QPushButton::clicked,this,[this]{const QColor chosen=QColorDialog::getColor(QColor::fromRgbF(brush_color_.r,brush_color_.g,brush_color_.b),this,QStringLiteral("Brush Color"));if(chosen.isValid()){brush_color_={static_cast<float>(chosen.redF()),static_cast<float>(chosen.greenF()),static_cast<float>(chosen.blueF()),1};color_button_->setStyleSheet(QStringLiteral("background:%1;color:#101418;font-weight:600;").arg(chosen.name()));}});
 connect(brush_size_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){brush_settings_.diameter=static_cast<float>(v);});
 connect(brush_opacity_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){brush_settings_.opacity=static_cast<float>(v/100.0);});
 connect(brush_flow_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){brush_settings_.flow=static_cast<float>(v/100.0);});
 connect(brush_hardness_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){brush_settings_.hardness=static_cast<float>(v/100.0);});
 pl->addStretch();auto* note=new QLabel(QStringLiteral("CPU UV painting is active. GPU viewport projection, brush alpha, undo/redo and seam-aware 3D painting are still in development."),props);note->setWordWrap(true);note->setObjectName("mutedText");pl->addWidget(note);
 tabs->addTab(layers_page,QStringLiteral("Layers"));tabs->addTab(props,QStringLiteral("Properties"));
 auto* rd=makeDock(QStringLiteral("Layers & Properties"),tabs,this);addDockWidget(Qt::RightDockWidgetArea,rd);rd->setMinimumWidth(285);

 auto* log=new QWidget(this);auto* logl=new QVBoxLayout(log);logl->setContentsMargins(6,6,6,6);log_view_=new QPlainTextEdit(log);log_view_->setReadOnly(true);log_view_->setMaximumBlockCount(300);logl->addWidget(log_view_);
 auto* ld=makeDock(QStringLiteral("Log"),log,this);addDockWidget(Qt::BottomDockWidgetArea,ld);ld->setMaximumHeight(170);
 auto* status=new QWidget(this);auto* sl=new QHBoxLayout(status);sl->setContentsMargins(8,2,8,2);status_label_=new QLabel(QStringLiteral("No model loaded"),status);sl->addWidget(status_label_);sl->addStretch();sl->addWidget(new QLabel(QStringLiteral("Nova Painter • Development Preview"),status));statusBar()->addPermanentWidget(status,1);
 if(!viewport_->isVulkanAvailable()){statusBar()->showMessage(viewport_->errorString());appendLog(QStringLiteral("Vulkan unavailable: %1").arg(viewport_->errorString()));}
}
void MainWindow::createMenusAndToolbars(){
 auto* fm=menuBar()->addMenu(QStringLiteral("&File"));auto* open=fm->addAction(QStringLiteral("&Import Model..."));open->setShortcut(QKeySequence::Open);connect(open,&QAction::triggered,this,&MainWindow::openModel);fm->addSeparator();auto* exit=fm->addAction(QStringLiteral("E&xit"));connect(exit,&QAction::triggered,this,&QWidget::close);
 auto* edit=menuBar()->addMenu(QStringLiteral("&Edit"));edit->addAction(QStringLiteral("Undo"))->setEnabled(false);edit->addAction(QStringLiteral("Redo"))->setEnabled(false);
 auto* view=menuBar()->addMenu(QStringLiteral("&View"));auto* fit=view->addAction(QStringLiteral("Fit 3D and UV Views"));fit->setShortcut(QKeySequence(QStringLiteral("F")));connect(fit,&QAction::triggered,this,[this]{viewport_->fitToView();uv_editor_->fitToView();});view->addSeparator();for(auto* dock:findChildren<QDockWidget*>())view->addAction(dock->toggleViewAction());
 auto* help=menuBar()->addMenu(QStringLiteral("&Help"));auto* about=help->addAction(QStringLiteral("About Nova Painter"));connect(about,&QAction::triggered,this,[this]{QMessageBox::about(this,QStringLiteral("About Nova Painter"),QStringLiteral("Nova Painter development preview. Includes model import, Vulkan viewport, UV editor, CPU paint canvas and material-layer data core."));});
 auto* bar=addToolBar(QStringLiteral("Main Tools"));bar->setMovable(false);bar->addAction(open);bar->addAction(fit);bar->addSeparator();
 auto* select=bar->addAction(QStringLiteral("Select"));select->setCheckable(true);select->setChecked(true);
 auto* brush=bar->addAction(QStringLiteral("Brush"));brush->setCheckable(true);connect(brush,&QAction::toggled,this,[this,select](bool enabled){paint_mode_=enabled;uv_editor_->setPaintMode(enabled);select->setChecked(!enabled);statusBar()->showMessage(enabled?QStringLiteral("Brush mode — drag on the UV tile to paint"):QStringLiteral("Select mode"),3000);});
 connect(select,&QAction::toggled,this,[this,brush](bool enabled){if(enabled)brush->setChecked(false);});
}
void MainWindow::openModel(){
 const QString path=QFileDialog::getOpenFileName(this,QStringLiteral("Import 3D Model"),{},QStringLiteral("3D models (*.fbx *.obj *.gltf *.glb *.dae *.3ds);;All files (*.*)"));if(path.isEmpty())return;
 import::AssimpUvMesh mesh;if(!viewport_->loadModelFile(path,&mesh)){QMessageBox::critical(this,QStringLiteral("Model import failed"),viewport_->errorString());appendLog(QStringLiteral("Import failed: %1").arg(viewport_->errorString()));return;}
 uv_editor_->setMesh(make_uv_editor_mesh(mesh));const QString name=QFileInfo(path).fileName();status_label_->setText(QStringLiteral("%1 • %2 triangles • %3 UV charts").arg(name).arg(mesh.indices.size()/3U).arg(mesh.chart_count));
 appendLog(QStringLiteral("Imported %1 (%2 triangles, %3 UV charts)").arg(name).arg(mesh.indices.size()/3U).arg(mesh.chart_count));auto* item=new QTreeWidgetItem({name});asset_tree_->topLevelItem(0)->addChild(item);asset_tree_->expandAll();
}
void MainWindow::addPaintLayer(){
 constexpr std::uint32_t size=1024;painting::PaintCanvas canvas;canvas.width=size;canvas.height=size;canvas.rgba.assign(static_cast<std::size_t>(size)*size*4U,0.0F);
 material::Image image;image.width=size;image.height=size;image.components=4;image.pixels=canvas.rgba;
 material::Layer layer;layer.name="Paint Layer "+std::to_string(paint_layers_.size()+1);layer.channels.emplace(material::Channel::BaseColor,std::move(image));
 std::string error;if(!material_stack_.add_layer(std::move(layer),&error)){appendLog(QStringLiteral("Could not add layer: %1").arg(QString::fromStdString(error)));return;}
 paint_layers_.push_back(std::move(canvas));active_layer_=paint_layers_.size()-1;
 auto* item=new QTreeWidgetItem({QStringLiteral("Paint Layer %1").arg(paint_layers_.size()),QStringLiteral("Paint")});item->setData(0,Qt::UserRole,static_cast<qulonglong>(active_layer_));layer_tree_->addTopLevelItem(item);layer_tree_->setCurrentItem(item);
 refreshPaintPreview();appendLog(QStringLiteral("Added 1024 × 1024 CPU paint layer."));
}
void MainWindow::applyPaintStroke(const QVector<QPointF>& points){
 if(paint_layers_.empty()){appendLog(QStringLiteral("Add a paint layer before painting."));statusBar()->showMessage(QStringLiteral("Add a Paint Layer first"),3000);return;}
 std::vector<painting::StrokePoint> samples;samples.reserve(static_cast<std::size_t>(points.size()));
 constexpr float resolution=1024.0F;for(const auto& uv:points)samples.push_back({static_cast<float>(uv.x()*resolution),static_cast<float>((1.0-uv.y())*resolution),1.0F,0,0});
 const auto stroke=painting::generate_dabs(samples,brush_settings_);if(!stroke.success){appendLog(QStringLiteral("Brush stroke rejected: %1").arg(QString::fromStdString(stroke.error)));return;}
 auto& canvas=paint_layers_[active_layer_];const auto painted=painting::apply_stroke(canvas,stroke.dabs,brush_color_);if(!painted.success){appendLog(QStringLiteral("Paint failed: %1").arg(QString::fromStdString(painted.error)));return;}
 auto layer=material_stack_.layers()[active_layer_];auto& channel=layer.channels[material::Channel::BaseColor];channel.pixels=canvas.rgba;
 std::string error;if(!material_stack_.replace_layer(active_layer_,std::move(layer),&error)){appendLog(QStringLiteral("Layer update failed: %1").arg(QString::fromStdString(error)));return;}
 refreshPaintPreview();appendLog(QStringLiteral("Paint stroke: %1 dabs, %2 pixels touched.").arg(stroke.dabs.size()).arg(painted.pixels_touched));
}
void MainWindow::refreshPaintPreview(){
 if(paint_layers_.empty()){uv_editor_->setPaintPreview({});return;}
 const auto& c=paint_layers_[active_layer_];QImage image(static_cast<int>(c.width),static_cast<int>(c.height),QImage::Format_RGBA8888);
 for(std::uint32_t y=0;y<c.height;++y){auto* row=image.scanLine(static_cast<int>(y));for(std::uint32_t x=0;x<c.width;++x){const std::size_t i=(static_cast<std::size_t>(y)*c.width+x)*4U;row[x*4U]=static_cast<uchar>(std::lround(c.rgba[i]*255));row[x*4U+1]=static_cast<uchar>(std::lround(c.rgba[i+1]*255));row[x*4U+2]=static_cast<uchar>(std::lround(c.rgba[i+2]*255));row[x*4U+3]=static_cast<uchar>(std::lround(c.rgba[i+3]*255));}}
 uv_editor_->setPaintPreview(image);
}
void MainWindow::appendLog(const QString& message){if(log_view_)log_view_->appendPlainText(message);}
void MainWindow::applyWorkspaceStyle(){
 setStyleSheet(QStringLiteral("QMainWindow,QWidget{background:#25282d;color:#d8dce2;}QMenuBar,QMenu,QToolBar{background:#30343a;color:#e4e7eb;border:0;}QMenuBar::item:selected,QMenu::item:selected{background:#087f78;}QDockWidget{color:#e2e6eb;font-weight:600;}QDockWidget::title{background:#30343a;padding:7px;}QTreeWidget,QListWidget,QPlainTextEdit{background:#1c1f23;border:1px solid #3b4149;alternate-background-color:#252a30;}QTreeWidget::item:selected,QListWidget::item:selected{background:#087f78;}QPushButton{background:#3a4149;border:1px solid #4a535d;border-radius:3px;padding:5px 8px;}QPushButton:hover{background:#4a555f;}QPushButton:disabled{color:#777e87;}QTabBar::tab{background:#30343a;padding:7px 14px;}QTabBar::tab:selected{background:#087f78;}QLabel#panelHeading{color:#54c7bd;font-weight:700;padding:5px 0;}QLabel#mutedText{color:#9ba3ad;}QStatusBar{background:#171a1e;color:#aeb6c0;}"));
}
} // namespace nova::ui
