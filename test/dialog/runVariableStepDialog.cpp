#include <iostream>
#include <qapplication.h>
#include "default/DefaultPreference.h"
#include "qt/VariableStepDialog.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

// shows a VariableStepDialog as a standalone window
int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/dark.qss");

    VariableStepDialog dialog(defaultPreferences());
    dialog.setWindowTitle("Variable Step");

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
