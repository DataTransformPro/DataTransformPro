#include <iostream>
#include <qapplication.h>
#include "qt/FunctionDialog.h"
#include "model/transform/DataFrameSpec.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

// shows a FunctionDialog as a standalone window
int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/light.qss");

    DataFrameSpec input("input");
    for (const char* name : {"id", "price", "quantity", "discount"}) {
        input.appendField(std::make_shared<FieldSpec>(name, realColumn));
    }
    DataFrameSpec output("output");
    for (const char* name : {"total", "subtotal", "tax"}) {
        output.appendField(std::make_shared<FieldSpec>(name, realColumn));
    }

    FieldSpecPtr inputField = input.getField(0);
    FieldSpecPtr outputField = input.getField(1);
    // as if the link from the first input field to the first output field was chosen
    FunctionDialog dialog(input, output, inputField, outputField);
    dialog.setWindowTitle("Function");

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
