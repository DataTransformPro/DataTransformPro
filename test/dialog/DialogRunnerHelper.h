#ifndef DIALOGRUNNERHELPER_H
#define DIALOGRUNNERHELPER_H
#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <iostream>

namespace dtp {

// applies a stylesheet resource (e.g. ":/image/dark.qss") to the whole app; a missing one only warns
inline void loadStyleSheet(QApplication& app, const QString& resource) {
    QFile styleSheetFile(resource);
    if (!styleSheetFile.open(QFile::ReadOnly | QFile::Text)) {
        std::cerr << "Failed to load stylesheet" << std::endl;
        return;
    }
    app.setStyleSheet(QLatin1String(styleSheetFile.readAll()));
    // QLineEdit family comes from the platform fixed font (ai/ui_standard.md); the qss sets only its size
    QApplication::setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont), "QLineEdit");
}

}  // namespace dtp

#endif
