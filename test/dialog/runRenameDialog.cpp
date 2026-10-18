#include <qapplication.h>
#include "qt/RenameDialog.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

#include <iostream>

using namespace dtp;

int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/dark.qss");

    // the first argument is the current name to rename
    const std::string current = argc > 1 ? argv[1] : "orders.R";
    RenameDialog dialog("Rename", current);

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Renamed: " << current << " -> " << dialog.name() << std::endl;
    } else {
        std::cout << "Cancelled" << std::endl;
    }
}
