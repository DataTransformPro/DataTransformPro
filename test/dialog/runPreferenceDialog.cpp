#include <iostream>
#include <qapplication.h>
#include "../../src/app/DataTransformPro.h"
#include "../../src/qt/PreferenceDialog.h"
#include "../../src/system/CrashHelper.h"

using namespace dtp;

int main(int argc, char* argv[]) {
    installCrashHandler();
    std::shared_ptr<QApplication> app = std::make_shared<QApplication>(argc, argv);

    QFile styleSheetFile(":/image/dtp.qss");
    if (styleSheetFile.open(QFile::ReadOnly | QFile::Text)) {
        app->setStyleSheet(QLatin1String(styleSheetFile.readAll()));
        styleSheetFile.close();
    } else {
        std::cerr << "Failed to load stylesheet" << std::endl;
    }

    const UserPreferenceListPtr list = std::make_shared<UserPreferenceList>();
    list->load(std::filesystem::path(REPO_DIR) / ".DataTransformPro" / "preference.json");
    PreferenceDialog dialog(list);

    if (dialog.exec() == QDialog::Accepted) {
        UserPreferenceListPtr updated = dialog.preferences();

        std::cout << "Updated preferences:" << std::endl;
        for (const UserPreferencePtr& pref : updated->preferences()) {
            std::cout << pref->name() << " : " << pref->value() << std::endl;
        }
    }
}
