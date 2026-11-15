#include <qapplication.h>
#include "qt/transform/AddStringFunctionWidget.h"
#include "model/transform/DataFrameSpec.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

// shows an AddStringFunctionWidget as a standalone window
int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/light.qss");

    DataFrameSpec input("input");
    for (const char* name : {"id", "first_name", "last_name", "city"}) {
        input.appendField(std::make_shared<FieldSpec>(name, characterColumn));
    }
    DataFrameSpec output("output");
    for (const char* name : {"full_name", "initials", "city_code"}) {
        output.appendField(std::make_shared<FieldSpec>(name, characterColumn));
    }

    AddStringFunctionWidget widget(input, output);
    widget.setWindowTitle("String Function");
    widget.show();

    return QApplication::exec();
}
