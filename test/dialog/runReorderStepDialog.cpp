#include <iostream>
#include <qapplication.h>
#include "default/DefaultPreference.h"
#include "qt/ReorderStepDialog.h"
#include "model/transform/DataFrameSpec.h"
#include "model/transform/ReorderStep.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

// shows a ReorderStepDialog as a standalone window
int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/dark.qss");

    // mixed types, so each field type icon is shown
    DataFrameSpec spec("input");
    spec.appendField(std::make_shared<FieldSpec>("id", integerColumn));
    spec.appendField(std::make_shared<FieldSpec>("name", characterColumn));
    spec.appendField(std::make_shared<FieldSpec>("age", characterColumn));
    spec.appendField(std::make_shared<FieldSpec>("weight", realColumn));
    spec.appendField(std::make_shared<FieldSpec>("active", booleanColumn));

    // output starts empty, as TransformQtModel creates it
    const UserPreferenceListPtr preferences = defaultPreferences();
    const auto reorderStep = std::make_shared<ReorderStep>("Reorder", std::make_shared<Pipeline>(preferences), spec, DataFrameSpec(spec.name()));
    ReorderStepDialog dialog(reorderStep, preferences);
    dialog.setWindowTitle("Reorder Step");

    if (dialog.exec() == QDialog::Accepted) {
        reorderStep->debugPrint();
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
