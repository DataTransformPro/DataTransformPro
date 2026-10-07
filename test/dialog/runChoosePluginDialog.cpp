#include <qapplication.h>
#include <qfile.h>
#include "../../src/qt/ChoosePluginDialog.h"
#include "../../src/plugin/PluginLibrary.h"
#include "../../src/system/CrashHelper.h"

#include <iostream>

using namespace dtp;
using namespace api;

int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    QFile styleSheetFile(":/image/dark.qss");
    if (styleSheetFile.open(QFile::ReadOnly | QFile::Text)) {
        app.setStyleSheet(QLatin1String(styleSheetFile.readAll()));
        styleSheetFile.close();
    } else {
        std::cerr << "Failed to load stylesheet" << std::endl;
    }

    // offers the report plugins from test/samplePlugins; --installed uses the real plugins/ dir instead
    const bool installed = app.arguments().contains("--installed");
    const PluginLibraryPtr library = installed ? std::make_shared<PluginLibrary>()
                                               : std::make_shared<PluginLibrary>(QStringLiteral(REPO_DIR "/test/samplePlugins"));
    library->load();

    const std::vector<ReportPluginInterface*> reports = library->pluginsMatching<ReportPluginInterface>();
    if (reports.empty()) {
        std::cerr << "No report plugins found in " << library->path().toStdString() << std::endl;
    }
    ChoosePluginDialog dialog(reports);

    if (dialog.exec() == QDialog::Accepted) {
        const std::optional<std::size_t> index = dialog.selectedIndex();
        if (index) {
            std::cout << "Accepted: " << reports[*index]->pluginName().toStdString() << std::endl;
        } else {
            std::cout << "Accepted with no selection" << std::endl;
        }
    }
}
