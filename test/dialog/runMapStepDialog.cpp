#include <iostream>
#include <qapplication.h>
#include "qt/MapStepDialog.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

// shows a MapStepDialog as a standalone window
int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/light.qss");

    MapStepDialog dialog;
    dialog.setWindowTitle("Map Step");

    dialog.testSetup();

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
