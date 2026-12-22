#pragma once

#include <QMainWindow>
#include <QVulkanInstance>
#ifdef NOVA_WITH_MODEL_IMPORT
#include "../import/model_loader.h"
#endif

class VulkanViewport;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void buildMenus();
    void buildToolBar();
    void buildDockPanels();
    QWidget *makeAssetShelf();
    QWidget *makeUvEditor();
    QWidget *makeLayerPanel();

    QVulkanInstance m_vulkanInstance;
    VulkanViewport *m_viewport = nullptr;
    bool m_vulkanReady = false;
#ifdef NOVA_WITH_MODEL_IMPORT
    nova::import::ModelData m_loadedModel;
#endif
};
