#include <iostream>
#include <qapplication.h>
#include "default/DefaultPreference.h"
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

    loadStyleSheet(app, ":/image/dark.qss");

    // mixed types, so each field type icon is shown
    DataFrameSpec input("input");
    input.appendField(std::make_shared<FieldSpec>("id", integerColumn));
    input.appendField(std::make_shared<FieldSpec>("name", characterColumn));
    input.appendField(std::make_shared<FieldSpec>("age", characterColumn));
    input.appendField(std::make_shared<FieldSpec>("color", characterColumn));
    input.appendField(std::make_shared<FieldSpec>("weight", realColumn));
    input.appendField(std::make_shared<FieldSpec>("active", booleanColumn));
    DataFrameSpec output("output");
    output.appendField(std::make_shared<FieldSpec>("identifier", integerColumn));
    output.appendField(std::make_shared<FieldSpec>("surname", characterColumn));
    output.appendField(std::make_shared<FieldSpec>("carColor", characterColumn));
    output.appendField(std::make_shared<FieldSpec>("starsign", characterColumn));
    output.appendField(std::make_shared<FieldSpec>("balance", realColumn));
    output.appendField(std::make_shared<FieldSpec>("enabled", booleanColumn));

    // positions: name = 1, age = 2 in input; surname = 1, carColor = 2 in output
    const UserPreferenceListPtr preferences = defaultPreferences();
    const auto mapStep = std::make_shared<MapStep>("Map", std::make_shared<Pipeline>(preferences), input, output);
    mapStep->mapTransform(1, lowercase, 1, std::string(FUNC_LOWERCASE));
    mapStep->mapTransform(2, uppercase, 2, std::string(FUNC_UPPERCASE));

    // plain mappings (no function): id -> identifier, weight -> balance, active -> enabled
    mapStep->map(0, 0);
    mapStep->map(4, 4);
    mapStep->map(5, 5);
    MapStepDialog dialog(input, output, mapStep, preferences);
    dialog.setWindowTitle("Map Step");

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
