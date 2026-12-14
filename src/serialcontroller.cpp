#include "serialcontroller.h"
#include <QDebug>
#include <QSettings>

SerialController::SerialController(QObject *parent)
    : QObject(parent)
#ifdef _WIN32
    , m_hSerial(INVALID_HANDLE_VALUE)
#endif
    , m_connected(false)
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(25); // Poll cada 25 ms
    connect(m_pollTimer, &QTimer::timeout, this, &SerialController::pollSerialData);
}

SerialController::~SerialController()
{
    disconnectPort();
}

QStringList SerialController::availablePorts()
{
    QStringList ports;

#ifdef _WIN32
    // Consultar puertos COM registrados en el registro de Windows
    QSettings registry("HKEY_LOCAL_MACHINE\\HARDWARE\\DEVICEMAP\\SERIALCOMM", QSettings::NativeFormat);
    QStringList keys = registry.allKeys();
    for (const QString &key : keys) {
        QString port = registry.value(key).toString();
        if (!port.isEmpty() && !ports.contains(port)) {
            ports << port;
        }
    }

    // Fallback: Si no hay permisos de registro, verificar los COM habituales
    if (ports.isEmpty()) {
        for (int i = 1; i <= 16; ++i) {
            QString testPort = QString("COM%1").arg(i);
            QString devName = QString("\\\\.\\%1").arg(testPort);
            HANDLE h = CreateFileA(devName.toLocal8Bit().constData(),
                                   GENERIC_READ | GENERIC_WRITE,
                                   0, NULL, OPEN_EXISTING, 0, NULL);
            if (h != INVALID_HANDLE_VALUE) {
                ports << testPort;
                CloseHandle(h);
            }
        }
    }
#endif

    if (ports.isEmpty()) {
        ports << "COM1" << "COM2" << "COM3" << "COM4"; // Defaults para selección manual
    }

    return ports;
}

bool SerialController::connectPort(const QString &portName, qint32 baudRate)
{
    disconnectPort();

#ifdef _WIN32
    QString devName = QString("\\\\.\\%1").arg(portName);
    m_hSerial = CreateFileA(devName.toLocal8Bit().constData(),
                            GENERIC_READ | GENERIC_WRITE,
                            0,
                            NULL,
                            OPEN_EXISTING,
                            0,
                            NULL);

    if (m_hSerial == INVALID_HANDLE_VALUE) {
        emit errorOccurred(tr("No se pudo abrir el puerto %1 (Error %2)").arg(portName).arg(GetLastError()));
        emit connectionChanged(false, portName);
        return false;
    }

    DCB dcbSerialParams;
    memset(&dcbSerialParams, 0, sizeof(dcbSerialParams));
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

    if (!GetCommState(m_hSerial, &dcbSerialParams)) {
        CloseHandle(m_hSerial);
        m_hSerial = INVALID_HANDLE_VALUE;
        emit errorOccurred(tr("Error al obtener estado de %1").arg(portName));
        return false;
    }

    dcbSerialParams.BaudRate = static_cast<DWORD>(baudRate);
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity   = NOPARITY;

    if (!SetCommState(m_hSerial, &dcbSerialParams)) {
        CloseHandle(m_hSerial);
        m_hSerial = INVALID_HANDLE_VALUE;
        emit errorOccurred(tr("Error al configurar baudrate en %1").arg(portName));
        return false;
    }

    COMMTIMEOUTS timeouts;
    memset(&timeouts, 0, sizeof(timeouts));
    timeouts.ReadIntervalTimeout         = 50;
    timeouts.ReadTotalTimeoutConstant    = 50;
    timeouts.ReadTotalTimeoutMultiplier  = 10;
    timeouts.WriteTotalTimeoutConstant   = 50;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    SetCommTimeouts(m_hSerial, &timeouts);

    m_connected = true;
    m_portName = portName;
    m_buffer.clear();
    m_pollTimer->start();

    emit connectionChanged(true, portName);
    return true;
#else
    Q_UNUSED(portName);
    Q_UNUSED(baudRate);
    return false;
#endif
}

void SerialController::disconnectPort()
{
    if (m_connected) {
        m_pollTimer->stop();
#ifdef _WIN32
        if (m_hSerial != INVALID_HANDLE_VALUE) {
            CloseHandle(m_hSerial);
            m_hSerial = INVALID_HANDLE_VALUE;
        }
#endif
        m_connected = false;
        emit connectionChanged(false, m_portName);
    }
}

bool SerialController::isConnected() const
{
    return m_connected;
}

void SerialController::pollSerialData()
{
#ifdef _WIN32
    if (!m_connected || m_hSerial == INVALID_HANDLE_VALUE) return;

    DWORD errors;
    COMSTAT status;
    ClearCommError(m_hSerial, &errors, &status);

    if (status.cbInQue > 0) {
        QByteArray chunk(status.cbInQue, '\0');
        DWORD bytesRead = 0;
        if (ReadFile(m_hSerial, chunk.data(), status.cbInQue, &bytesRead, NULL) && bytesRead > 0) {
            chunk.resize(bytesRead);
            m_buffer.append(chunk);

            int newlineIndex;
            while ((newlineIndex = m_buffer.indexOf('\n')) != -1) {
                QByteArray lineBytes = m_buffer.left(newlineIndex);
                m_buffer.remove(0, newlineIndex + 1);

                QString line = QString::fromUtf8(lineBytes).trimmed();
                if (!line.isEmpty()) {
                    emit rawLineReceived(line);
                    parseLine(line);
                }
            }
        }
    }
#endif
}

void SerialController::sendRaw(const QString &message)
{
    if (!m_connected) {
        emit errorOccurred(tr("No conectado al puerto serie"));
        return;
    }

    QString dataToSend = message;
    if (!dataToSend.endsWith('\n')) {
        dataToSend.append('\n');
    }

    QByteArray bytes = dataToSend.toUtf8();

#ifdef _WIN32
    if (m_hSerial != INVALID_HANDLE_VALUE) {
        DWORD bytesWritten = 0;
        WriteFile(m_hSerial, bytes.constData(), static_cast<DWORD>(bytes.size()), &bytesWritten, NULL);
    }
#endif

    emit rawLineSent(dataToSend.trimmed());
}

void SerialController::sendPower(bool turnOn)
{
    // Formato de comando hacia LPC845: $PWR,1*XX\n o $PWR,0*XX\n
    QString cmd = QString("$PWR,%1").arg(turnOn ? 1 : 0);
    QString chk = calculateChecksum(cmd.mid(1));
    sendRaw(QString("%1*%2\n").arg(cmd, chk));
}

void SerialController::sendCruise(bool activate)
{
    // Formato de comando hacia LPC845: $CRU,1*XX\n o $CRU,0*XX\n
    QString cmd = QString("$CRU,%1").arg(activate ? 1 : 0);
    QString chk = calculateChecksum(cmd.mid(1));
    sendRaw(QString("%1*%2\n").arg(cmd, chk));
}

QString SerialController::calculateChecksum(const QString &data)
{
    quint8 xorSum = 0;
    for (QChar c : data) {
        xorSum ^= static_cast<quint8>(c.toLatin1());
    }
    return QString("%1").arg(xorSum, 2, 16, QChar('0')).toUpper();
}

bool SerialController::verifyChecksum(const QString &payload, const QString &expectedCrc)
{
    return calculateChecksum(payload).compare(expectedCrc.trimmed(), Qt::CaseInsensitive) == 0;
}

void SerialController::parseLine(const QString &line)
{
    // Formato esperado: $HEADER,P1,P2...[*XX]
    if (!line.startsWith('$')) {
        return;
    }

    QString working = line.mid(1); // Remover '$'
    QString payload = working;

    if (working.contains('*')) {
        QStringList parts = working.split('*');
        payload = parts.value(0);
        QString crc = parts.value(1);
        if (!verifyChecksum(payload, crc)) {
            qWarning() << "Error de Checksum en trama:" << line;
            return;
        }
    }

    QStringList fields = payload.split(',');
    if (fields.isEmpty()) return;

    QString header = fields.value(0).toUpper();

    if (header == "COMB") {
        // $COMB,<porcentaje>,<estado_fsm>
        // estado: 0: VACIO, 1: RESERVA, 2: CARGADO, 3: SOBRELLENADO, 4: ERROR
        int porcentaje = fields.value(1).toInt();
        int estadoFsm = fields.value(2).toInt();
        emit combustibleReceived(porcentaje, estadoFsm);
    }
    else if (header == "VEL") {
        // $VEL,<kmh>
        int kmh = fields.value(1).toInt();
        emit velocidadReceived(kmh);
    }
    else if (header == "RPM") {
        // $RPM,<rpm>
        int rpm = fields.value(1).toInt();
        emit rpmReceived(rpm);
    }
    else if (header == "MAR") {
        // $MAR,<marcha> (R, N, 1, 2, 3, 4)
        QString marcha = fields.value(1).toUpper();
        emit marchaReceived(marcha);
    }
    else if (header == "ERR") {
        // $ERR,<codigo>,<descripcion>
        int codigo = fields.value(1).toInt();
        QString desc = fields.mid(2).join(" ");
        emit fallaReceived(codigo, desc);
    }
    else if (header == "PWR") {
        bool encendido = (fields.value(1).toInt() == 1);
        emit estadoMotorReceived(encendido);
    }
    else if (header == "CRU") {
        bool activo = (fields.value(1).toInt() == 1);
        emit cruceroReceived(activo);
    }
}
