#ifndef DIALOGRUNNERHELPER_H
#define DIALOGRUNNERHELPER_H
#include <QApplication>
#include <QFile>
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
}

}  // namespace dtp

#endif
