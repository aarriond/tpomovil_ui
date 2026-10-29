#ifndef CIRCULARGAUGE_H
#define CIRCULARGAUGE_H

#include <QWidget>
#include <QString>
#include <QColor>

class CircularGauge : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(double value READ value WRITE setValue)

public:
    explicit CircularGauge(QWidget *parent = nullptr);

    double value() const { return m_value; }
    double minValue() const { return m_minValue; }
    double maxValue() const { return m_maxValue; }
    QString title() const { return m_title; }
    QString units() const { return m_units; }
    QString statusText() const { return m_statusText; }

public slots:
    void setValue(double val);
    void setRange(double minVal, double maxVal);
    void setTitle(const QString &title);
    void setUnits(const QString &units);
    void setPrimaryColor(const QColor &color);
    void setWarningColor(const QColor &color);
    void setWarningThreshold(double threshold, bool triggerBelow = true);
    void setStatusText(const QString &status);

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    double m_value;
    double m_minValue;
    double m_maxValue;
    QString m_title;
    QString m_units;
    QString m_statusText;

    QColor m_primaryColor;
    QColor m_warningColor;
    double m_warningThreshold;
    bool m_warningBelow;
    bool m_hasWarning;
};

#endif // CIRCULARGAUGE_H
