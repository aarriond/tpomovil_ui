#include "gearindicator.h"
#include <QPainter>
#include <QPaintEvent>

GearIndicator::GearIndicator(QWidget *parent)
    : QWidget(parent)
    , m_currentGear("N")
    , m_gears({"R", "N", "1", "2", "3", "4"})
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void GearIndicator::setGear(const QString &gear)
{
    QString g = gear.trimmed().toUpper();
    if (m_gears.contains(g)) {
        m_currentGear = g;
        update();
    }
}

QSize GearIndicator::sizeHint() const
{
    return QSize(240, 60);
}

QSize GearIndicator::minimumSizeHint() const
{
    return QSize(180, 50);
}

void GearIndicator::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    // Contenedor rectangular oscuro con esquinas redondeadas
    QRectF bgRect = rect().adjusted(2, 2, -2, -2);
    p.setBrush(QColor(18, 22, 30));
    p.setPen(QPen(QColor(50, 62, 85), 1.5));
    p.drawRoundedRect(bgRect, 8, 8);

    // Etiqueta superior "CAMBIO"
    QFont labelFont("Segoe UI", 7, QFont::DemiBold);
    p.setFont(labelFont);
    p.setPen(QColor(130, 145, 170));
    p.drawText(QRectF(bgRect.left() + 8, bgRect.top() + 4, 80, 12), Qt::AlignLeft, "CAMBIO");

    // Espacio para los botones de las marchas
    int count = m_gears.size();
    qreal availWidth = bgRect.width() - 16;
    qreal slotWidth = availWidth / count;
    qreal slotHeight = bgRect.height() - 24;
    qreal startY = bgRect.top() + 18;

    for (int i = 0; i < count; ++i) {
        QString g = m_gears.at(i);
        bool isActive = (g == m_currentGear);

        QRectF slotRect(bgRect.left() + 8 + i * slotWidth + 2, startY, slotWidth - 4, slotHeight);

        if (isActive) {
            // Marcha activa: Resaltada en azul/cyan o ámbar para R
            QColor highlight = (g == "R") ? QColor(255, 82, 82) : QColor(0, 210, 255);
            p.setBrush(highlight);
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(slotRect, 5, 5);

            QFont gearFont("Segoe UI", 12, QFont::Bold);
            p.setFont(gearFont);
            p.setPen(QColor(10, 15, 25)); // Texto oscuro contrastado
            p.drawText(slotRect, Qt::AlignCenter, g);
        } else {
            // Marcha inactiva
            p.setBrush(QColor(28, 34, 46));
            p.setPen(QPen(QColor(45, 55, 75), 1));
            p.drawRoundedRect(slotRect, 5, 5);

            QFont gearFont("Segoe UI", 11, QFont::Normal);
            p.setFont(gearFont);
            p.setPen(QColor(100, 115, 140));
            p.drawText(slotRect, Qt::AlignCenter, g);
        }
    }
}
