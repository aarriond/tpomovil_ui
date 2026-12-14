#ifndef GEARINDICATOR_H
#define GEARINDICATOR_H

#include <QWidget>
#include <QStringList>

class GearIndicator : public QWidget
{
    Q_OBJECT
public:
    explicit GearIndicator(QWidget *parent = nullptr);

    QString currentGear() const { return m_currentGear; }

public slots:
    void setGear(const QString &gear);

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    QString m_currentGear;
    QStringList m_gears;
};

#endif // GEARINDICATOR_H
