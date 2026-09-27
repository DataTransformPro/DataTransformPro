#include <iostream>
#include <qapplication.h>
#include "../../src/app/DataTransformPro.h"
#include "../../src/model/convert/InputConversion.h"
#include "../../src/qt/FieldAnalyzerDialog.h"
#include "../../src/system/CrashHelper.h"

using namespace dtp;

std::shared_ptr<FieldAnalyzerDialog> loadFile(const std::string& fileName) {
    std::filesystem::path path(fileName);
    std::vector<std::string> lines;
    sampleFile(path, 100, lines);
    DelimiterAnalyzerPtr analyzer = std::make_shared<DelimiterAnalyzer>(lines);
    analyzer->analyzeFully();
    return std::make_shared<FieldAnalyzerDialog>(analyzer);
}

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

    std::shared_ptr<FieldAnalyzerDialog> dialog = loadFile((std::filesystem::path(REPO_DIR) / "data" / "category_only.csv").string());

    if (dialog->exec() == QDialog::Accepted) {
        InputConversionPtr conv = dialog->results();
        std::cout << "Accepted" << std::endl;
    } else {
        std::cout << "Rejected" << std::endl;
    }
    return 0;
}
