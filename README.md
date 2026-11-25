<<<<<<< Updated upstream
# info2_2025
=======
# info2_2026 - UI hecha en Qt (TPO Móvil)
>>>>>>> Stashed changes

## Descripción

Interfaz gráfica de usuario (**Tablero de Control e Instrumentación Virtual**) para el Trabajo Práctico Obligatorio (TPO) de la materia **Informática II (UTN FRBA - Plan 2023)**.

<<<<<<< Updated upstream
Para el código del MCUXPRESSO: https://github.com/aarriond/tpomovil_server

Para el código del umodel y diseños adicionales de hardware: https://github.com/aarriond/tpomovil_fsm
=======
Este repositorio contiene el código C++ del proyecto en **Qt Creator** para la PC, encargado de conectarse inalámbricamente mediante **Bluetooth (HC-05 / UART)** con el microcontrolador **NXP LPC845**, graficar las variables del vehículo en tiempo real y enviar comandos de encendido y velocidad crucero.
>>>>>>> Stashed changes

* **Código de firmware LPC845 (MCUXpresso):** [aarriond/tpomovil_server](https://github.com/aarriond/tpomovil_server)  
* **Desarrollo de hardware y esquemáticos (KiCad):** [aarriond/tpomovil_cad](https://github.com/aarriond/tpomovil_cad)  
* **Código de la interfaz gráfica (Qt):** [aarriond/tpomovil_ui](https://github.com/aarriond/tpomovil_ui)  
* **Repositorio general integrador:** [aarriond/tpomovil_general](https://github.com/aarriond/tpomovil_general)  

---

## 1. Diseño del Tablero Virtual (Basado en el Boceto Oficial)

La interfaz reproduce fielmente la distribución funcional planteada en el boceto de la documentación del proyecto (`documentacion/images/07_boceto_ui.png`):

```text
┌──────────────────────────────────────────────────────────────────────────────┐
│  [ᛒ] ENLACE BLUETOOTH (HC-05)   [COM3 ▼] [⟳] [9600 ▼] [Conectar]  ● Estado  │
├──────────────────────────────────────┬───────────────────────────────────────┤
│  [ PANEL IZQUIERDO - COMANDOS ]      │  [ PANEL DERECHO - INSTRUMENTAL ]     │
│                                      │                                       │
│  ┌────────────────────────────────┐  │   ╭─────────╮     ╭─────────╮         │
│  │    BOTÓN ENCENDIDO / APAGADO   │  │  ( VELOCIDAD )   ( RPM MOTOR )        │
│  └────────────────────────────────┘  │   ╰─────────╯     ╰─────────╯         │
│                                      │        0..120 km/h     0..200 RPM     │
│  ┌────────────────────────────────┐  │                                       │
│  │   VELOCIDAD CRUCERO / MANUAL   │  │              ╭─────────╮              │
│  │        [ DESACTIVADA ]         │  │             ( COMBUSTIBLE )           │
│  └────────────────────────────────┘  │              ╰─────────╯              │
│                                      │                0..100 %               │
│  ┌────────────────────────────────┐  │                                       │
│  │   ESTADO OPERATIVO (LPC845)    │  │  ┌─────────────────────────────────┐  │
│  │   Motor: APAGADO / EN MARCHA   │  │  │ CAMBIO: [ R ][ N ][ 1 ][ 2 ]... │  │
│  │   Tanque: CARGADO / RESERVA... │  │  └─────────────────────────────────┘  │
│  └────────────────────────────────┘  │                                       │
├──────────────────────────────────────┴───────────────────────────────────────┤
│  [ MONITOR DE TELEMETRÍA UART / QSerialPort ]                                │
│  > 14:15:02.120 [RX] $COMB,85,2*1F (CARGADO)                                 │
│  > 14:15:02.140 [RX] $VEL,45*2A                                             │
└──────────────────────────────────────────────────────────────────────────────┘
```

### Componentes Principales:
1. **Barra Superior (Conectividad Bluetooth HC-05):**
   * Selector dinámico de puertos serie (`COM1`, `COM2`, `COM3`, etc.).
   * Botón de refresco (`⟳`) y selector de Baudrate (9600 por defecto para el HC-05 en modo datos, 115200).
   * Indicador LED de estado de enlace (Conectado / Desconectado).
   * **Modo Demo:** Permite iniciar una simulación interna de aceleración, cambios y vaciado de tanque para probar o defender la interfaz sin necesidad de conectar el hardware físico.
2. **Panel Izquierdo (Comandos y Estado Global):**
   * **Botón Encendido/Apagado:** Conmuta el estado de encendido del vehículo (`$PWR,1` / `$PWR,0`) con feedback visual (Verde: En marcha / Rojo: Apagado).
   * **Botón Velocidad Crucero/Manual:** Activa/desactiva el régimen de velocidad constante (`$CRU,1` / `$CRU,0`). Habilitado exclusivamente cuando el motor está en marcha y en la marcha máxima (`4`), tal como especifican las bases del TPO.
   * **Tarjeta de Estado Operativo:** Refleja el estado de las FSMs del microcontrolador (Motor, Tanque y alertas de fallas mecánicas por interrupción `PINT`).
3. **Panel Derecho (Instrumentación Virtual Circular):**
   * **Velocímetro:** Dial circular de $0$ a $120\text{ km/h}$.
   * **RPM Motor (Tacómetro):** Dial circular de $0$ a $200\text{ RPM}$ con advertencia visual al superar las $150\text{ RPM}$ máximas (ralentí a $15\text{ RPM}$).
   * **Nivel de Combustible (%):** Dial con umbral de alerta configurado en $\le 20\%$ para indicar estado de **RESERVA** y advertencia en **VACÍO** o **SOBRELLENADO**.
   * **Indicador de Marchas (`CAMBIO`):** Matriz visual con los estados `R`, `N`, `1`, `2`, `3`, `4`, iluminando la marcha actualmente engranada.

---

## 2. Arquitectura de Software en C++ (Capa 4 GUI)

El proyecto sigue una estricta separación de responsabilidades:

* **`SerialController` (`src/serialcontroller.h`, `src/serialcontroller.cpp`):**  
  Encapsula la comunicación serie a bajo nivel sobre Windows (COM API), gestionando el buffer de recepción por líneas (`\n`), cálculo y verificación de Checksum XOR, y desacoplamiento con la interfaz gráfica mediante Signals y Slots.
* **`CircularGauge` (`src/circulargauge.h`, `src/circulargauge.cpp`):**  
  Widget personalizado implementado con `QPainter`. Dibuja los diales circulares vectoriales con escalas radiales, zonas de advertencia cromáticas y tipografía automotriz.
* **`GearIndicator` (`src/gearindicator.h`, `src/gearindicator.cpp`):**  
  Widget para la caja selectora de cambios con resaltado cromático según marcha activa.
* **`MainWindow` (`src/mainwindow.h`, `src/mainwindow.cpp`):**  
  Ventana principal que ensambla los paneles, orquesta las señales de telemetría y controla el temporizador de simulación.

---

## 3. Estructura del Sistema de Logging y Telemetría

El sistema de logging está estructurado en **tres niveles funcionales** para garantizar trazabilidad, depuración y monitoreo sin degradar el rendimiento:

```text
[ Microcontrolador LPC845 ]
             │  Tramas ASCII delimitadas ($...*CRC\n)
             ▼
┌────────────────────────────────────────────────────────┐
│  1. CAPTURA Y PARSING (SerialController)               │
│  - Reensambla líneas completas en buffer FIFO.         │
│  - Valida el Checksum XOR de la trama.                 │
│  - Emite señales: rawLineReceived(line), errorOccurred │
└───────────────────────────┬────────────────────────────┘
                            │ Signals (Qt Event Loop)
┌───────────────────────────▼────────────────────────────┐
│  2. FORMATEO Y ESTAMPADO TEMPORAL (MainWindow)         │
│  - Timestamp milimétrico: [hh:mm:ss.zzz]               │
│  - Discriminación por sentido: [RX] Cyan / [TX] Ámbar  │
│  - Diagnósticos y alertas: [ERROR] Rojo / [INFO]       │
└───────────────────────────┬────────────────────────────┘
                            │ HTML Formatted Text
┌───────────────────────────▼────────────────────────────┐
│  3. CONSOLA VISUAL DE TELEMETRÍA (QTextEdit)          │
│  - Renderizado en tiempo real con fuente monospace.    │
│  - Línea de comandos para inyección manual de tramas.  │
└────────────────────────────────────────────────────────┘
```

### Protocolo de Tramas Soportado:

| Tipo | Formato de Trama | Descripción / Ejemplo |
| :--- | :--- | :--- |
| **Combustible** | `$COMB,<porcentaje>,<estado_fsm>*CRC\n` | `$COMB,85,2*1F\n` $\rightarrow$ 85%, Estado 2 (`CARGADO`). |
| **Velocímetro** | `$VEL,<kmh>*CRC\n` | `$VEL,60*2A\n` $\rightarrow$ 60 km/h. |
| **Tacómetro** | `$RPM,<rpm>*CRC\n` | `$RPM,120*3C\n` $\rightarrow$ 120 RPM. |
| **Transmisión** | `$MAR,<marcha>*CRC\n` | `$MAR,3*08\n` $\rightarrow$ Tercera velocidad. |
| **Fallas** | `$ERR,<codigo>,<texto>*CRC
` | `$ERR,E01,INTERRUPCION_SECUENCIA*CRC
` $ightarrow$ Falla de combustión (`E01`) o de medición de combustible (`E02`). |
| **Comando Encendido** | `$PWR,<1/0>*CRC\n` | `$PWR,1*20\n` $\rightarrow$ Orden de encender motor desde UI. |
| **Comando Crucero** | `$CRU,<1/0>*CRC\n` | `$CRU,1*35\n` $\rightarrow$ Orden de fijar velocidad crucero. |


> [!NOTE]
> **Cambios pendientes en el código (a hacer manualmente)**, según la revisión de las FSMs del firmware:
> * **Códigos de falla:** el firmware envía el código como texto (`E01`, `E02`), igual que en el LCD. Hoy `SerialController` lo convierte a entero, por lo que `E01` se leería como 0. Hay que tratarlo como texto en `fallaReceived` y `onFallaReceived`.
> * **`$PWR` y `$CRU` van en los dos sentidos:** el tablero envía la orden y el firmware informa el estado real. El estado de encendido y de velocidad crucero se actualiza solo con lo que informa el firmware; el modo demo es la única excepción.
> * **Arranque con freno:** el firmware rechaza el encendido si el freno no está pisado. El aviso de arranque rechazado debe incluir ese motivo.
> * **Velocidad crucero:** el firmware descarta la activación si no está en 4.ª o si el acelerador no está pisado por encima de ralentí. El tablero puede seguir habilitando el botón solo en 4.ª; la condición del acelerador la controla el firmware.

---

## 4. Compilación y Ejecución

El proyecto soporta tanto **qmake** como **CMake**:

### Opción A: Desde Qt Creator (Recomendada)
1. Abrir **Qt Creator**.
2. Seleccionar *File* $\rightarrow$ *Open File or Project...*.
3. Elegir el archivo `tpomovil_ui.pro` (o `CMakeLists.txt`).
4. Seleccionar el Kit instalado (**Desktop Qt 6.x.x MinGW 64-bit**).
5. Presionar **Run** (`Ctrl+R`) o **Build** (`Ctrl+B`).

### Opción B: Por línea de comandos (MinGW)
```bash
cd D:/DescargasLocales/Repositorios/tpomovil_ui
qmake tpomovil_ui.pro
mingw32-make
./release/tpomovil_ui.exe
```

---

## Organización del Flujo Git del Proyecto:

* **`main`:** Rama principal protegida. Solo contiene código probado y funcional.
* **`release/version`:** Ramas de consolidación previas al PR hacia main.
* **`feature/issuenumber`:** Ramas de desarrollo de módulos o funciones específicas.
