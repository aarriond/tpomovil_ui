#include "mainwindow.h"
#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Configuración general de la aplicación
    QApplication::setApplicationName("TPO Movil UI");
    QApplication::setOrganizationName("UTN FRBA - Informatica II");
    QApplication::setApplicationVersion("1.0.0");

    // Intentar aplicar estilo Fusion para consistencia multiplataforma
    a.setStyle(QStyleFactory::create("Fusion"));

    MainWindow w;
    w.show();

    return a.exec();
}
