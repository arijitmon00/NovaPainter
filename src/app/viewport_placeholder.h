#pragma once

#include <QWidget>

class ViewportPlaceholder final : public QWidget
{
    Q_OBJECT

public:
    explicit ViewportPlaceholder(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};
