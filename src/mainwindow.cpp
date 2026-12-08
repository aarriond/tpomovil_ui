#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDateTime>
#include <QMessageBox>
#include <QIcon>
#include <QSplitter>
#include <QFrame>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_serial(new SerialController(this))
    , m_motorEncendido(false)
    , m_cruceroActivo(false)
    , m_currentGear("N")
    , m_demoTimer(new QTimer(this))
    , m_demoStep(0)
    , m_demoFase(0)
{
    setupUi();
    setupStyling();
    setupConnections();

    // Cargar puertos disponibles al inicio
    onRefreshPortsClicked();

    setWindowTitle(tr("TPO Móvil - Tablero de Control e Instrumentación (Informática II)"));
    resize(980, 720);
    setMinimumSize(850, 600);
}

MainWindow::~MainWindow()
{
    if (m_demoTimer->isActive()) {
        m_demoTimer->stop();
    }
}

void MainWindow::setupUi()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(16);

    // ==========================================
    // 1. BARRA SUPERIOR (Bluetooth & Conexión)
    // ==========================================
    QFrame *headerFrame = new QFrame(this);
    headerFrame->setObjectName("headerFrame");
    QHBoxLayout *headerLayout = new QHBoxLayout(headerFrame);
    headerLayout->setContentsMargins(12, 8, 12, 8);
    headerLayout->setSpacing(12);

    // Ícono Bluetooth estilizado
    QLabel *btIcon = new QLabel("ᛒ", this);
    btIcon->setObjectName("bluetoothIcon");
    headerLayout->addWidget(btIcon);

    QLabel *btTitle = new QLabel(tr("<b>ENLACE BLUETOOTH (HC-05)</b>"), this);
    headerLayout->addWidget(btTitle);

    headerLayout->addSpacing(10);

    m_portCombo = new QComboBox(this);
    m_portCombo->setMinimumWidth(110);
    headerLayout->addWidget(m_portCombo);

    m_btnRefreshPorts = new QPushButton(tr("⟳"), this);
    m_btnRefreshPorts->setToolTip(tr("Refrescar puertos COM"));
    m_btnRefreshPorts->setMaximumWidth(36);
    headerLayout->addWidget(m_btnRefreshPorts);

    m_baudCombo = new QComboBox(this);
    m_baudCombo->addItem("9600", 9600);
    m_baudCombo->addItem("115200", 115200);
    headerLayout->addWidget(m_baudCombo);

    m_btnConnect = new QPushButton(tr("Conectar"), this);
    m_btnConnect->setObjectName("btnConnect");
    headerLayout->addWidget(m_btnConnect);

    m_lblBluetoothStatus = new QLabel(tr("● Desconectado"), this);
    m_lblBluetoothStatus->setObjectName("lblBluetoothStatus");
    headerLayout->addWidget(m_lblBluetoothStatus);

    headerLayout->addStretch();

    // Botón para modo demostración / prueba sin hardware
    m_btnDemoMode = new QPushButton(tr("Modo Demo: OFF"), this);
    m_btnDemoMode->setObjectName("btnDemoMode");
    m_btnDemoMode->setCheckable(true);
    m_btnDemoMode->setToolTip(tr("Simula recepción de tramas serie sin hardware conectado"));
    headerLayout->addWidget(m_btnDemoMode);

    mainLayout->addWidget(headerFrame);

    // ==========================================
    // 2. PANEL CENTRAL (Boceto: Controles a la Izquierda / Instrumentos a la Derecha)
    // ==========================================
    QHBoxLayout *dashboardLayout = new QHBoxLayout();
    dashboardLayout->setSpacing(24);

    // ------------------------------------------
    // 2.A. PANEL IZQUIERDO: COMANDOS
    // ------------------------------------------
    QVBoxLayout *leftPanelLayout = new QVBoxLayout();
    leftPanelLayout->setSpacing(20);

    // Botón Encendido/Apagado (Según Boceto)
    m_btnPower = new QPushButton(tr("ENCENDER MOTOR"), this);
    m_btnPower->setObjectName("btnPower");
    m_btnPower->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_btnPower->setMinimumHeight(80);
    leftPanelLayout->addWidget(m_btnPower);

    // Botón Velocidad Crucero/Manual (Según Boceto)
    m_btnCruise = new QPushButton(tr("VELOCIDAD CRUCERO\n[ DESACTIVADA ]"), this);
    m_btnCruise->setObjectName("btnCruise");
    m_btnCruise->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_btnCruise->setMinimumHeight(80);
    m_btnCruise->setEnabled(false); // Solo operable en marcha máxima y motor encendido
    leftPanelLayout->addWidget(m_btnCruise);

    // Freno simulado (solo modo demo): el protocolo no tiene trama de freno; el
    // firmware cancela el crucero al frenar y lo informa con $CRU,0.
    m_btnDemoFreno = new QPushButton(tr("SIMULAR FRENO (DEMO)"), this);
    m_btnDemoFreno->setObjectName("btnDemoFreno");
    m_btnDemoFreno->setToolTip(tr("Simula que el firmware canceló el crucero por freno ($CRU,0)"));
    m_btnDemoFreno->setEnabled(false); // Solo con el crucero activo
    m_btnDemoFreno->setVisible(false); // Solo en modo demo
    leftPanelLayout->addWidget(m_btnDemoFreno);

    // Tarjeta de Estado del Vehículo y Tanque
    QGroupBox *statusGroup = new QGroupBox(tr("ESTADO OPERATIVO (LPC845)"), this);
    QVBoxLayout *statusGroupLayout = new QVBoxLayout(statusGroup);
    statusGroupLayout->setSpacing(10);

    m_lblFsmEstado = new QLabel(tr("Motor: <b>APAGADO</b>"), this);
    m_lblTanqueEstado = new QLabel(tr("Tanque: <b>MIDIENDO...</b>"), this);
    m_lblFallaBanner = new QLabel(tr("SISTEMA OK"), this);
    m_lblFallaBanner->setObjectName("lblFallaBanner");
    m_lblFallaBanner->setAlignment(Qt::AlignCenter);

    statusGroupLayout->addWidget(m_lblFsmEstado);
    statusGroupLayout->addWidget(m_lblTanqueEstado);
    statusGroupLayout->addWidget(m_lblFallaBanner);
    leftPanelLayout->addWidget(statusGroup);

    leftPanelLayout->addStretch();
    dashboardLayout->addLayout(leftPanelLayout, 4);

    // ------------------------------------------
    // 2.B. PANEL DERECHO: INSTRUMENTAL VIRTUAL (3 Relojes + Cambio)
    // ------------------------------------------
    QVBoxLayout *rightPanelLayout = new QVBoxLayout();
    rightPanelLayout->setSpacing(14);

    // Marcadores Circulares en fila o columna
    QHBoxLayout *gaugesLayout = new QHBoxLayout();
    gaugesLayout->setSpacing(16);

    // 1. Velocímetro (Boceto: círculo superior)
    m_gaugeSpeed = new CircularGauge(this);
    m_gaugeSpeed->setTitle(tr("Velocímetro"));
    m_gaugeSpeed->setUnits("km/h");
    m_gaugeSpeed->setRange(0, 120);
    m_gaugeSpeed->setPrimaryColor(QColor(0, 210, 255)); // Cyan
    m_gaugeSpeed->setValue(0);
    gaugesLayout->addWidget(m_gaugeSpeed);

    // 2. Tacómetro / RPM motor (Boceto: círculo medio)
    m_gaugeRpm = new CircularGauge(this);
    m_gaugeRpm->setTitle(tr("RPM Motor"));
    m_gaugeRpm->setUnits("RPM");
    m_gaugeRpm->setRange(0, 200); // 15 rpm ralentí a 150 rpm máxima
    m_gaugeRpm->setPrimaryColor(QColor(255, 170, 0)); // Ámbar
    m_gaugeRpm->setWarningThreshold(160, false);     // Advertencia arriba de 160
    m_gaugeRpm->setValue(0);
    gaugesLayout->addWidget(m_gaugeRpm);

    // 3. Nivel de Combustible (Boceto: círculo inferior)
    m_gaugeFuel = new CircularGauge(this);
    m_gaugeFuel->setTitle(tr("Combustible"));
    m_gaugeFuel->setUnits("%");
    m_gaugeFuel->setRange(0, 100);
    m_gaugeFuel->setPrimaryColor(QColor(0, 230, 118)); // Verde
    m_gaugeFuel->setWarningColor(QColor(255, 68, 68));  // Rojo para reserva/vacío
    m_gaugeFuel->setWarningThreshold(20, true);         // Alerta en < 20% (RESERVA)
    m_gaugeFuel->setStatusText(tr("MIDIENDO"));
    m_gaugeFuel->setValue(0);
    gaugesLayout->addWidget(m_gaugeFuel);

    rightPanelLayout->addLayout(gaugesLayout);

    // Indicador de Cambio (Boceto: rectángulo CAMBIO)
    m_gearIndicator = new GearIndicator(this);
    m_gearIndicator->setGear("N");
    rightPanelLayout->addWidget(m_gearIndicator);

    dashboardLayout->addLayout(rightPanelLayout, 6);
    mainLayout->addLayout(dashboardLayout);

    // ==========================================
    // 3. PANEL INFERIOR (Consola de tramas serie)
    // ==========================================
    m_consoleGroup = new QGroupBox(tr("MONITOR DE TELEMETRÍA (UART QSerialPort)"), this);
    QVBoxLayout *consoleLayout = new QVBoxLayout(m_consoleGroup);
    consoleLayout->setContentsMargins(8, 8, 8, 8);
    consoleLayout->setSpacing(6);

    m_consoleLog = new QTextEdit(this);
    m_consoleLog->setObjectName("consoleLog");
    m_consoleLog->setReadOnly(true);
    m_consoleLog->setMaximumHeight(110);
    consoleLayout->addWidget(m_consoleLog);

    QHBoxLayout *manualSendLayout = new QHBoxLayout();
    m_manualInput = new QLineEdit(this);
    m_manualInput->setPlaceholderText(tr("Comando manual (ej: $PWR,1 o $CRU,0)..."));
    m_btnManualSend = new QPushButton(tr("Enviar Trama"), this);
    manualSendLayout->addWidget(m_manualInput);
    manualSendLayout->addWidget(m_btnManualSend);
    consoleLayout->addLayout(manualSendLayout);

    mainLayout->addWidget(m_consoleGroup);
}

void MainWindow::setupStyling()
{
    // Hoja de estilo moderna en modo oscuro automotriz
    QString qss = R"(
        QMainWindow {
            background-color: #0f131a;
        }
        QWidget {
            color: #d8e2ec;
            font-family: 'Segoe UI', sans-serif;
            font-size: 13px;
        }
        #headerFrame {
            background-color: #171d28;
            border: 1px solid #283344;
            border-radius: 8px;
        }
        #bluetoothIcon {
            color: #00d2ff;
            font-size: 20px;
            font-weight: bold;
        }
        #lblBluetoothStatus {
            color: #ff5252;
            font-weight: bold;
        }
        QGroupBox {
            background-color: #171d28;
            border: 1px solid #283344;
            border-radius: 8px;
            margin-top: 12px;
            padding-top: 14px;
            font-weight: bold;
            color: #8da4be;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 6px;
        }
        QComboBox {
            background-color: #1f2736;
            border: 1px solid #37465c;
            border-radius: 4px;
            padding: 4px 8px;
            color: #ffffff;
        }
        QPushButton {
            background-color: #263246;
            border: 1px solid #3d4f6c;
            border-radius: 6px;
            padding: 6px 14px;
            font-weight: bold;
            color: #e2ecf7;
        }
        QPushButton:hover {
            background-color: #34445f;
            border-color: #00d2ff;
        }
        QPushButton:pressed {
            background-color: #1b2432;
        }
        #btnPower {
            background-color: #1b382b;
            border: 2px solid #00e676;
            color: #00e676;
            font-size: 16px;
            border-radius: 8px;
        }
        #btnPower:hover {
            background-color: #234d3b;
        }
        #btnCruise {
            background-color: #212c3d;
            border: 2px solid #3d4f6c;
            color: #8da4be;
            font-size: 14px;
            border-radius: 8px;
        }
        #btnCruise:enabled {
            border-color: #ffaa00;
            color: #ffaa00;
        }
        #btnCruise:enabled:hover {
            background-color: #3a2e15;
        }
        #lblFallaBanner {
            background-color: #152c1e;
            color: #00e676;
            padding: 8px;
            border-radius: 4px;
            font-weight: bold;
            font-size: 14px;
        }
        #consoleLog {
            background-color: #0b0e14;
            color: #00e676;
            font-family: 'Consolas', 'Courier New', monospace;
            font-size: 11px;
            border: 1px solid #232c3b;
            border-radius: 4px;
        }
        QLineEdit {
            background-color: #151b24;
            border: 1px solid #2d3b4f;
            border-radius: 4px;
            padding: 6px;
            color: #ffffff;
            font-family: 'Consolas', monospace;
        }
    )";

    setStyleSheet(qss);
}

void MainWindow::setupConnections()
{
    // Serial Controls
    connect(m_btnRefreshPorts, &QPushButton::clicked, this, &MainWindow::onRefreshPortsClicked);
    connect(m_btnConnect, &QPushButton::clicked, this, &MainWindow::onConnectClicked);

    // Controller signals
    connect(m_serial, &SerialController::connectionChanged, this, &MainWindow::onConnectionChanged);
    connect(m_serial, &SerialController::errorOccurred, this, &MainWindow::onSerialError);
    connect(m_serial, &SerialController::combustibleReceived, this, &MainWindow::onCombustibleReceived);
    connect(m_serial, &SerialController::velocidadReceived, this, &MainWindow::onVelocidadReceived);
    connect(m_serial, &SerialController::rpmReceived, this, &MainWindow::onRpmReceived);
    connect(m_serial, &SerialController::marchaReceived, this, &MainWindow::onMarchaReceived);
    connect(m_serial, &SerialController::fallaReceived, this, &MainWindow::onFallaReceived);
    connect(m_serial, &SerialController::estadoMotorReceived, this, &MainWindow::onEstadoMotorReceived);
    connect(m_serial, &SerialController::cruceroReceived, this, &MainWindow::onCruceroReceived);

    connect(m_serial, &SerialController::rawLineReceived, this, [this](const QString &line) {
        logRawLine(line, true);
    });
    connect(m_serial, &SerialController::rawLineSent, this, [this](const QString &line) {
        logRawLine(line, false);
    });

    // UI Buttons
    connect(m_btnPower, &QPushButton::clicked, this, &MainWindow::onPowerBtnClicked);
    connect(m_btnCruise, &QPushButton::clicked, this, &MainWindow::onCruiseBtnClicked);
    connect(m_btnManualSend, &QPushButton::clicked, this, &MainWindow::onManualSendClicked);
    connect(m_manualInput, &QLineEdit::returnPressed, this, &MainWindow::onManualSendClicked);

    // Demo Mode
    connect(m_btnDemoMode, &QPushButton::toggled, this, &MainWindow::onDemoModeToggled);
    connect(m_demoTimer, &QTimer::timeout, this, &MainWindow::onDemoTick);
    connect(m_btnDemoFreno, &QPushButton::clicked, this, &MainWindow::onDemoFrenoClicked);
}

void MainWindow::onRefreshPortsClicked()
{
    m_portCombo->clear();
    QStringList ports = SerialController::availablePorts();
    if (ports.isEmpty()) {
        m_portCombo->addItem(tr("Sin puertos"));
        m_btnConnect->setEnabled(false);
    } else {
        m_portCombo->addItems(ports);
        m_btnConnect->setEnabled(true);
    }
}

void MainWindow::onConnectClicked()
{
    if (m_serial->isConnected()) {
        m_serial->disconnectPort();
    } else {
        QString port = m_portCombo->currentText();
        qint32 baud = m_baudCombo->currentData().toInt();
        if (!m_serial->connectPort(port, baud)) {
            QMessageBox::warning(this, tr("Error de Conexión"), tr("No se pudo abrir el puerto %1.").arg(port));
        }
    }
}

void MainWindow::onConnectionChanged(bool connected, const QString &portName)
{
    if (connected) {
        m_lblBluetoothStatus->setText(tr("● Conectado (%1)").arg(portName));
        m_lblBluetoothStatus->setStyleSheet("color: #00e676; font-weight: bold;");
        m_btnConnect->setText(tr("Desconectar"));
        m_portCombo->setEnabled(false);
        m_baudCombo->setEnabled(false);
    } else {
        m_lblBluetoothStatus->setText(tr("● Desconectado"));
        m_lblBluetoothStatus->setStyleSheet("color: #ff5252; font-weight: bold;");
        m_btnConnect->setText(tr("Conectar"));
        m_portCombo->setEnabled(true);
        m_baudCombo->setEnabled(true);
    }
}

void MainWindow::onSerialError(const QString &errorMsg)
{
    logRawLine(QString("[ERROR] %1").arg(errorMsg), true);
}

void MainWindow::onPowerBtnClicked()
{
    bool nuevoEstado = !m_motorEncendido;
    m_serial->sendPower(nuevoEstado);

    // Si estamos en modo demo, actualizar directamente
    if (m_btnDemoMode->isChecked()) {
        onEstadoMotorReceived(nuevoEstado);
    }
}

void MainWindow::onCruiseBtnClicked()
{
    bool nuevoCrucero = !m_cruceroActivo;
    m_serial->sendCruise(nuevoCrucero);

    if (m_btnDemoMode->isChecked()) {
        onCruceroReceived(nuevoCrucero);
    }
}

void MainWindow::onManualSendClicked()
{
    QString msg = m_manualInput->text().trimmed();
    if (!msg.isEmpty()) {
        m_serial->sendRaw(msg);
        m_manualInput->clear();
    }
}

void MainWindow::onCombustibleReceived(int porcentaje, int estadoFsm)
{
    m_gaugeFuel->setValue(porcentaje);

    // Mapeo según especificaciones del TPO:
    // 0: VACIO, 1: RESERVA, 2: CARGADO, 3: SOBRELLENADO, 4: ERROR
    switch (estadoFsm) {
        case 0:
            m_gaugeFuel->setStatusText(tr("VACÍO"));
            m_lblTanqueEstado->setText(tr("Tanque: <b style='color:#ff5252;'>VACÍO (Motor apagado)</b>"));
            break;
        case 1:
            m_gaugeFuel->setStatusText(tr("RESERVA"));
            m_lblTanqueEstado->setText(tr("Tanque: <b style='color:#ffaa00;'>RESERVA (&lt; 20%)</b>"));
            break;
        case 2:
            m_gaugeFuel->setStatusText(tr("CARGADO"));
            m_lblTanqueEstado->setText(tr("Tanque: <b style='color:#00e676;'>CARGADO (%1%)</b>").arg(porcentaje));
            break;
        case 3:
            m_gaugeFuel->setStatusText(tr("SOBRELLENADO"));
            m_lblTanqueEstado->setText(tr("Tanque: <b style='color:#ff5252;'>SOBRELLENADO</b>"));
            break;
        case 4:
        default:
            m_gaugeFuel->setStatusText(tr("ERROR MED"));
            m_lblTanqueEstado->setText(tr("Tanque: <b style='color:#ff5252;'>ERROR MEDICIÓN</b>"));
            break;
    }
}

void MainWindow::onVelocidadReceived(int kmh)
{
    m_gaugeSpeed->setValue(kmh);
}

void MainWindow::onRpmReceived(int rpm)
{
    m_gaugeRpm->setValue(rpm);
}

void MainWindow::onMarchaReceived(const QString &marcha)
{
    m_currentGear = marcha.toUpper();
    m_gearIndicator->setGear(m_currentGear);

    // La velocidad crucero solo se permite en marcha máxima ("4") según consigna
    m_btnCruise->setEnabled(m_motorEncendido && (m_currentGear == "4"));
}

void MainWindow::onFallaReceived(int codigo, const QString &desc)
{
    m_lblFallaBanner->setText(tr("⚠ FALLA [%1]: %2").arg(codigo).arg(desc));
    m_lblFallaBanner->setStyleSheet("background-color: #3d1515; color: #ff5252; padding: 8px; border-radius: 4px; font-weight: bold;");
}

void MainWindow::onEstadoMotorReceived(bool encendido)
{
    m_motorEncendido = encendido;
    if (encendido) {
        m_btnPower->setText(tr("APAGAR MOTOR"));
        m_btnPower->setStyleSheet("background-color: #3d1515; border: 2px solid #ff5252; color: #ff5252; font-size: 16px; border-radius: 8px;");
        m_lblFsmEstado->setText(tr("Motor: <b style='color:#00e676;'>EN MARCHA</b>"));
        m_btnCruise->setEnabled(m_currentGear == "4");
    } else {
        m_btnPower->setText(tr("ENCENDER MOTOR"));
        m_btnPower->setStyleSheet("background-color: #1b382b; border: 2px solid #00e676; color: #00e676; font-size: 16px; border-radius: 8px;");
        m_lblFsmEstado->setText(tr("Motor: <b style='color:#ffaa00;'>APAGADO</b>"));
        m_btnCruise->setEnabled(false);
        m_gaugeSpeed->setValue(0);
        m_gaugeRpm->setValue(0);
        onCruceroReceived(false);
    }
}

void MainWindow::onCruceroReceived(bool activo)
{
    m_cruceroActivo = activo;
    m_btnDemoFreno->setEnabled(activo);
    if (activo) {
        m_btnCruise->setText(tr("VELOCIDAD CRUCERO\n[ ACTIVA (FIJA) ]"));
        m_btnCruise->setStyleSheet("background-color: #3a2e15; border: 2px solid #ffaa00; color: #ffaa00; font-size: 14px; border-radius: 8px;");
    } else {
        m_btnCruise->setText(tr("VELOCIDAD CRUCERO\n[ DESACTIVADA ]"));
        m_btnCruise->setStyleSheet("");
    }
}

void MainWindow::logRawLine(const QString &line, bool isIncoming)
{
    QString timeStr = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    QString prefix = isIncoming ? "<span style='color:#00d2ff;'>[RX]</span> " : "<span style='color:#ffaa00;'>[TX]</span> ";
    m_consoleLog->append(QString("<span style='color:#657b83;'>%1</span> %2%3").arg(timeStr, prefix, line.toHtmlEscaped()));
}

void MainWindow::onDemoModeToggled()
{
    bool demoActive = m_btnDemoMode->isChecked();
    if (demoActive) {
        m_btnDemoMode->setText(tr("Modo Demo: ON"));
        m_btnDemoMode->setStyleSheet("background-color: #005b8a; color: #ffffff; border-color: #00d2ff;");
        m_demoStep = 0;
        m_demoFase = 0;
        m_btnDemoFreno->setVisible(true);
        m_demoTimer->start(200); // Ticks cada 200 ms
        logRawLine(tr("[INFO] Modo demostración iniciado"), true);
    } else {
        m_btnDemoMode->setText(tr("Modo Demo: OFF"));
        m_btnDemoMode->setStyleSheet("");
        m_demoTimer->stop();
        m_btnDemoFreno->setVisible(false);
        logRawLine(tr("[INFO] Modo demostración detenido"), true);
    }
}

void MainWindow::onDemoTick()
{
    m_demoStep++;

    // Simular encendido automático al paso 5
    if (m_demoStep == 5 && !m_motorEncendido) {
        onEstadoMotorReceived(true);
    }

    if (!m_motorEncendido) return;

    // Con el crucero activo, rpm, marcha y velocidad quedan fijas en el valor del
    // momento de la activación, igual que en el firmware, hasta que se cancele.
    if (!m_cruceroActivo) {
        m_demoFase++;

        // Simular RPM entre ralentí (15 rpm) y aceleración hasta 120 rpm
        int simulatedRpm = 15 + static_cast<int>(50.0 * (1.0 + qSin(m_demoFase * 0.1)));
        onRpmReceived(simulatedRpm);

        // Simular marcha y velocidad vinculada
        if (simulatedRpm < 30) {
            onMarchaReceived("1");
            onVelocidadReceived(simulatedRpm / 3);
        } else if (simulatedRpm < 60) {
            onMarchaReceived("2");
            onVelocidadReceived(simulatedRpm / 2);
        } else if (simulatedRpm < 90) {
            onMarchaReceived("3");
            onVelocidadReceived(static_cast<int>(simulatedRpm * 0.7));
        } else {
            onMarchaReceived("4");
            onVelocidadReceived(static_cast<int>(simulatedRpm * 0.9));
        }
    }

    // Simular consumo progresivo de combustible (100% bajando hasta reserva)
    int fuelLevel = 90 - (m_demoStep / 4) % 85;
    int estadoFsm = 2; // CARGADO
    if (fuelLevel < 20 && fuelLevel > 0) estadoFsm = 1; // RESERVA
    else if (fuelLevel <= 0) estadoFsm = 0; // VACIO

    onCombustibleReceived(fuelLevel, estadoFsm);

    // Simular una trama RX en la consola para visualizar formato real
    logRawLine(QString("$COMB,%1,%2*1A").arg(fuelLevel).arg(estadoFsm), true);
    logRawLine(QString("$VEL,%1*2B").arg(m_gaugeSpeed->value()), true);
}

void MainWindow::onDemoFrenoClicked()
{
    // Lo que enviaría el firmware al cancelar el crucero por freno.
    // 58 = XOR de los caracteres de "CRU,0" en hexadecimal.
    logRawLine(tr("[INFO] Freno simulado"), true);
    logRawLine(QStringLiteral("$CRU,0*58"), true);
    onCruceroReceived(false);
}
