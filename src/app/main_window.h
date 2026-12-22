#pragma once

#include <QMainWindow>
#include <QVulkanInstance>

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
    bool m_vulkanReady = false;
};
