#include <QtWidgets/QApplication>

#include "MainWindow.h"
#include "ThreadController.h"

using namespace dtp;

int main(int argc, char* argv[]) {
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    return a.exec();
}
