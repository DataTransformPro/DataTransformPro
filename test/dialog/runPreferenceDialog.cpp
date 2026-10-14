#include <iostream>
#include <qapplication.h>
#include "app/DataTransformPro.h"
#include "qt/PreferenceDialog.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/dtp.qss");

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
