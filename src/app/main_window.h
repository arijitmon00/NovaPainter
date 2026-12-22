#pragma once

#include <QMainWindow>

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
};
