#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    // Enable High DPI scaling for crisp premium visuals on 4K monitors
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication app(argc, argv);

    MainWindow window;
    window.show();
    
    // Run validation checks after showing window so they print live to the GUI terminal
    window.runStartupChecks();

    return app.exec();
}
