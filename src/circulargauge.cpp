#include "circulargauge.h"
#include <QPainter>
#include <QPaintEvent>
#include <QtMath>

CircularGauge::CircularGauge(QWidget *parent)
    : QWidget(parent)
    , m_value(0.0)
    , m_minValue(0.0)
    , m_maxValue(100.0)
    , m_title("GAUGE")
    , m_units("")
    , m_statusText("")
    , m_primaryColor(QColor(0, 210, 255))     // Cyan brillante
    , m_warningColor(QColor(255, 68, 68))     // Rojo alerta
    , m_warningThreshold(0.0)
    , m_warningBelow(true)
    , m_hasWarning(false)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CircularGauge::setValue(double val)
{
    if (val < m_minValue) val = m_minValue;
    if (val > m_maxValue) val = m_maxValue;
    if (qFuzzyCompare(m_value, val)) return;

    m_value = val;
    update();
}

void CircularGauge::setRange(double minVal, double maxVal)
{
    if (minVal >= maxVal) return;
    m_minValue = minVal;
    m_maxValue = maxVal;
    if (m_value < m_minValue) m_value = m_minValue;
    if (m_value > m_maxValue) m_value = m_maxValue;
    update();
}

void CircularGauge::setTitle(const QString &title)
{
    m_title = title;
    update();
}

void CircularGauge::setUnits(const QString &units)
{
    m_units = units;
    update();
}

void CircularGauge::setPrimaryColor(const QColor &color)
{
    m_primaryColor = color;
    update();
}

void CircularGauge::setWarningColor(const QColor &color)
{
    m_warningColor = color;
    update();
}

void CircularGauge::setWarningThreshold(double threshold, bool triggerBelow)
{
    m_warningThreshold = threshold;
    m_warningBelow = triggerBelow;
    m_hasWarning = true;
    update();
}

void CircularGauge::setStatusText(const QString &status)
{
    m_statusText = status;
    update();
}

QSize CircularGauge::sizeHint() const
{
    return QSize(180, 180);
}

QSize CircularGauge::minimumSizeHint() const
{
    return QSize(120, 120);
}

void CircularGauge::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    int side = qMin(width(), height());
    p.translate(width() / 2, height() / 2);
    p.scale(side / 200.0, side / 200.0);

    // Fondo del dial circular (estilo instrumental automotriz oscuro)
    QRectF outerRect(-90, -90, 180, 180);
    QRadialGradient bgGradient(0, 0, 95);
    bgGradient.setColorAt(0.0, QColor(25, 30, 42));
    bgGradient.setColorAt(0.85, QColor(14, 18, 26));
    bgGradient.setColorAt(1.0, QColor(40, 48, 65));
    p.setBrush(bgGradient);
    p.setPen(QPen(QColor(60, 72, 95), 2));
    p.drawEllipse(outerRect);

    // Parámetros de arco: 240 grados de recorrido
    // Inicio: 210° (abajo a la izquierda), gira en sentido horario -240°
    const double startAngleDeg = 210.0;
    const double totalSweepDeg = -240.0;
    QRectF arcRect(-72, -72, 144, 144);

    // 1. Arco de fondo (pista apagada)
    QPen trackPen(QColor(45, 55, 75), 10, Qt::SolidLine, Qt::RoundCap);
    p.setPen(trackPen);
    p.drawArc(arcRect, static_cast<int>(startAngleDeg * 16), static_cast<int>(totalSweepDeg * 16));

    // Determinar si está en zona de advertencia
    bool inWarning = false;
    if (m_hasWarning) {
        if (m_warningBelow && m_value <= m_warningThreshold) {
            inWarning = true;
        } else if (!m_warningBelow && m_value >= m_warningThreshold) {
            inWarning = true;
        }
    }

    QColor activeColor = inWarning ? m_warningColor : m_primaryColor;

    // 2. Arco activo según el valor
    double fraction = 0.0;
    if (m_maxValue > m_minValue) {
        fraction = (m_value - m_minValue) / (m_maxValue - m_minValue);
    }
    fraction = qBound(0.0, fraction, 1.0);

    if (fraction > 0.001) {
        QPen activePen(activeColor, 10, Qt::SolidLine, Qt::RoundCap);
        p.setPen(activePen);
        int sweep = static_cast<int>(fraction * totalSweepDeg * 16);
        p.drawArc(arcRect, static_cast<int>(startAngleDeg * 16), sweep);
    }

    // 3. Ticks de escala (marcas radiales)
    p.save();
    int numTicks = 6;
    for (int i = 0; i <= numTicks; ++i) {
        double angle = startAngleDeg + (static_cast<double>(i) / numTicks) * totalSweepDeg;
        double rad = qDegreesToRadians(angle);
        double cosA = qCos(rad);
        double sinA = -qSin(rad); // En Qt Y es hacia abajo

        QPointF pt1(cosA * 62, sinA * 62);
        QPointF pt2(cosA * 55, sinA * 55);

        p.setPen(QPen(QColor(130, 145, 170), 1.5));
        p.drawLine(pt1, pt2);
    }
    p.restore();

    // 4. Textos centrales
    // Título superior
    QFont titleFont("Segoe UI", 9, QFont::DemiBold);
    p.setFont(titleFont);
    p.setPen(QColor(170, 185, 210));
    QRectF titleRect(-70, -52, 140, 20);
    p.drawText(titleRect, Qt::AlignCenter, m_title.toUpper());

    // Valor digital central
    QFont valFont("Segoe UI", 24, QFont::Bold);
    p.setFont(valFont);
    p.setPen(activeColor);
    QRectF valRect(-70, -22, 140, 36);
    QString valStr = (m_maxValue <= 10.0) ? QString::number(m_value, 'f', 1) : QString::number(qRound(m_value));
    p.drawText(valRect, Qt::AlignCenter, valStr);

    // Unidades
    if (!m_units.isEmpty()) {
        QFont unitsFont("Segoe UI", 8, QFont::Normal);
        p.setFont(unitsFont);
        p.setPen(QColor(140, 155, 180));
        QRectF unitsRect(-70, 14, 140, 16);
        p.drawText(unitsRect, Qt::AlignCenter, m_units);
    }

    // Texto de estado (ej: CARGADO, RESERVA, SOBRELLENADO)
    if (!m_statusText.isEmpty()) {
        QFont statusFont("Segoe UI", 8, QFont::Bold);
        p.setFont(statusFont);
        p.setPen(inWarning ? m_warningColor : QColor(0, 230, 118));
        QRectF statusRect(-70, 34, 140, 16);
        p.drawText(statusRect, Qt::AlignCenter, m_statusText.toUpper());
    }
}
