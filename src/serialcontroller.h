#ifndef SERIALCONTROLLER_H
#define SERIALCONTROLLER_H

#include <QObject>
#include <QStringList>
#include <QByteArray>
#include <QTimer>

#ifdef _WIN32
#include <windows.h>
#endif

class SerialController : public QObject
{
    Q_OBJECT
public:
    explicit SerialController(QObject *parent = nullptr);
    ~SerialController();

    bool connectPort(const QString &portName, qint32 baudRate = 9600);
    void disconnectPort();
    bool isConnected() const;

    static QStringList availablePorts();

public slots:
    void sendPower(bool turnOn);
    void sendCruise(bool activate);
    void sendRaw(const QString &message);

signals:
    void connectionChanged(bool connected, const QString &portName);
    void combustibleReceived(int porcentaje, int estadoFsm);
    void velocidadReceived(int kmh);
    void rpmReceived(int rpm);
    void marchaReceived(const QString &marcha);
    void fallaReceived(int codigo, const QString &descripcion);
    void estadoMotorReceived(bool encendido);
    void cruceroReceived(bool activo);
    void rawLineReceived(const QString &line);
    void rawLineSent(const QString &line);
    void errorOccurred(const QString &errorMsg);

private slots:
    void pollSerialData();

private:
    void parseLine(const QString &line);
    bool verifyChecksum(const QString &payload, const QString &expectedCrc);
    QString calculateChecksum(const QString &data);

#ifdef _WIN32
    HANDLE m_hSerial;
#endif
    bool m_connected;
    QString m_portName;
    QTimer *m_pollTimer;
    QByteArray m_buffer;
};

#endif // SERIALCONTROLLER_H
