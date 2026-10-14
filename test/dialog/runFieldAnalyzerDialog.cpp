#include <iostream>
#include <qapplication.h>
#include "app/DataTransformPro.h"
#include "qt/FieldAnalyzerDialog.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

DelimiterAnalyzerPtr analyzeFile(const std::filesystem::path& path) {
    const std::vector<std::string> lines = sampleFile(path, 100);
    DelimiterAnalyzerPtr analyzer = std::make_shared<DelimiterAnalyzer>(lines);
    analyzer->analyzeFully();
    return analyzer;
}

int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/dtp.qss");

    FieldAnalyzerDialog dialog(analyzeFile(std::filesystem::path(REPO_DIR) / "data" / "category_only.csv"));

    if (dialog.exec() == QDialog::Accepted) {
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Rejected" << std::endl;
    }
    return 0;
}
