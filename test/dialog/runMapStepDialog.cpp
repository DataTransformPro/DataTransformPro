#include <iostream>
#include <qapplication.h>
#include "qt/MapStepDialog.h"
#include "model/transform/DataFrameSpec.h"
#include "model/transform/MapStep.h"
#include "qt/transform/FunctionNames.h"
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

    // positions: name = 1, age = 2 in input; surname = 1, carColor = 2 in output
    const auto mapStep = std::make_shared<MapStep>("Map", input, output);
    mapStep->mapTransform(1, lowercase, 1, FUNC_LOWERCASE);
    mapStep->mapTransform(2, uppercase, 2, FUNC_UPPERCASE);

    MapStepDialog dialog(input, output, mapStep);
    dialog.setWindowTitle("Map Step");

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
