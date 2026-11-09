#include <iostream>
#include <qapplication.h>
#include "qt/MapStepDialog.h"
#include "model/transform/DataFrameSpec.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

// shows a MapStepDialog as a standalone window
int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/light.qss");

    DataFrameSpec input("input");
    for (const char* name : {"id", "name", "age", "color"}) {
        input.appendField(std::make_shared<FieldSpec>(name, characterColumn));
    }
    DataFrameSpec output("output");
    for (const char* name : {"identifier", "surname", "carColor", "starsign", "balance"}) {
        output.appendField(std::make_shared<FieldSpec>(name, characterColumn));
    }

    MapStepDialog dialog(input, output);
    dialog.setWindowTitle("Map Step");

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
