
#include <qapplication.h>
#include <qfile.h>
#include "../../src/app/DataTransformPro.h"
#include "../../src/qt/PluginDialog.h"
#include "../../src/system/CrashHelper.h"

#include <iostream>
#include <regex>

using namespace dtp;
using namespace api;

PluginEntry createEntry() {
    PluginEntry entry;
    entry.name = "R Code Generator Plugin";
    entry.description = "Generate R code for descriptive analysis";
    entry.iid = "org.epistatic.RGeneratorPluginInterface/1.0";
    entry.handle = static_cast<KernelDensityPluginInterface*>(nullptr);
    entry.version = PluginVersion(2, 3, 23);
    entry.implementedInterfaces.push_back("org.epistatic.KernelDensityPluginInterface");
    return entry;
}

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

    // --samples shows the dummy plugins from test/samplePlugins instead of the real ones
    const bool samples = app.arguments().contains("--samples");
    const PluginLibraryPtr library = samples ? std::make_shared<PluginLibrary>(QStringLiteral(REPO_DIR "/test/samplePlugins"))
                                       : std::make_shared<PluginLibrary>();
    library->load();
    if (!samples) {
        library->addPlugin(createEntry());
    }
    PluginDialog dialog(library);

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    }
}
