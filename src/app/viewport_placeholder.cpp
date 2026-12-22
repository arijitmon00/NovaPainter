#include "viewport_placeholder.h"

#include <QFont>
#include <QPainter>
#include <QPaintEvent>

ViewportPlaceholder::ViewportPlaceholder(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(480, 320);
    setAutoFillBackground(false);
}

void ViewportPlaceholder::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(31, 36, 44));

    const int step = 32;
    painter.setPen(QPen(QColor(55, 64, 75), 1));
    for (int x = width() / 2 % step; x < width(); x += step)
        painter.drawLine(x, 0, x, height());
    for (int y = height() / 2 % step; y < height(); y += step)
        painter.drawLine(0, y, width(), y);

    painter.setPen(QPen(QColor(90, 105, 120), 1));
    painter.drawLine(width() / 2, 0, width() / 2, height());
    painter.drawLine(0, height() / 2, width(), height() / 2);

    QFont heading = painter.font();
    heading.setPointSize(18);
    heading.setBold(true);
    painter.setFont(heading);
    painter.setPen(QColor(225, 232, 240));
    const QRect titleRect(20, height() / 2 - 42, width() - 40, 32);
    painter.drawText(titleRect, Qt::AlignCenter, "NOVA PAINTER 3D VIEWPORT");

    QFont detail = painter.font();
    detail.setPointSize(10);
    detail.setBold(false);
    painter.setFont(detail);
    painter.setPen(QColor(160, 174, 190));
    painter.drawText(QRect(20, height() / 2 - 5, width() - 40, 28),
                     Qt::AlignCenter,
                     "Viewport UI ready  |  Vulkan renderer integration pending");

    painter.setPen(QColor(115, 185, 255));
    painter.drawLine(width() / 2 + 18, height() / 2 + 48,
                     width() / 2 + 78, height() / 2 + 48);
    painter.setPen(QColor(255, 115, 105));
    painter.drawLine(width() / 2 + 18, height() / 2 + 48,
                     width() / 2 + 18, height() / 2 - 12);
}
