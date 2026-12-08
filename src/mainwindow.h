#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QLineEdit>
#include <QTimer>
#include <QGroupBox>

#include "serialcontroller.h"
#include "circulargauge.h"
#include "gearindicator.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Serial UI slots
    void onRefreshPortsClicked();
    void onConnectClicked();
    void onConnectionChanged(bool connected, const QString &portName);
    void onSerialError(const QString &errorMsg);

    // Telemetry slots (Incoming from MCU)
    void onCombustibleReceived(int porcentaje, int estadoFsm);
    void onVelocidadReceived(int kmh);
    void onRpmReceived(int rpm);
    void onMarchaReceived(const QString &marcha);
    void onFallaReceived(int codigo, const QString &desc);
    void onEstadoMotorReceived(bool encendido);
    void onCruceroReceived(bool activo);

    // Controls slots (Outgoing to MCU)
    void onPowerBtnClicked();
    void onCruiseBtnClicked();
    void onManualSendClicked();

    // Log / Terminal slots
    void logRawLine(const QString &line, bool isIncoming);

    // Simulation / Demo Mode (permite probar la UI sin hardware conectado)
    void onDemoModeToggled();
    void onDemoTick();
    void onDemoFrenoClicked();

private:
    void setupUi();
    void setupStyling();
    void setupConnections();

    // Serial Communication
    SerialController *m_serial;

    // Header Controls
    QComboBox *m_portCombo;
    QComboBox *m_baudCombo;
    QPushButton *m_btnRefreshPorts;
    QPushButton *m_btnConnect;
    QLabel *m_lblBluetoothStatus;
    QPushButton *m_btnDemoMode;

    // Left Panel (Comandos y Estado)
    QPushButton *m_btnPower;
    QPushButton *m_btnCruise;
    QPushButton *m_btnDemoFreno;
    QLabel *m_lblFsmEstado;
    QLabel *m_lblTanqueEstado;
    QLabel *m_lblFallaBanner;

    // Right Panel (Instrumentación Virtual)
    CircularGauge *m_gaugeSpeed;
    CircularGauge *m_gaugeRpm;
    CircularGauge *m_gaugeFuel;
    GearIndicator *m_gearIndicator;

    // Bottom Panel (Consola de tramas serie)
    QGroupBox *m_consoleGroup;
    QTextEdit *m_consoleLog;
    QLineEdit *m_manualInput;
    QPushButton *m_btnManualSend;

    // Internal State
    bool m_motorEncendido;
    bool m_cruceroActivo;
    QString m_currentGear;

    // Demo Mode Timer
    QTimer *m_demoTimer;
    int m_demoStep;
    // Fase de la curva de rpm simulada: no avanza durante el crucero, así al
    // cancelarlo las rpm siguen desde el valor fijo en lugar de saltar.
    int m_demoFase;
};

#endif // MAINWINDOW_H
