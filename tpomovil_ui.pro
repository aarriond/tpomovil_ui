#-------------------------------------------------
# Proyecto: tpomovil_ui
# Materia: Informática II - UTN FRBA
# Descripción: Tablero Virtual / GUI para TPO Simulación de Automóvil (LPC845)
#-------------------------------------------------

QT += core gui widgets

CONFIG += c++17

TARGET = tpomovil_ui
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/serialcontroller.cpp \
    src/circulargauge.cpp \
    src/gearindicator.cpp

HEADERS += \
    src/mainwindow.h \
    src/serialcontroller.h \
    src/circulargauge.h \
    src/gearindicator.h
