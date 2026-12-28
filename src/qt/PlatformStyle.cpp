#include "PlatformStyle.h"

#include <algorithm>
#include <optional>
#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QStringList>

namespace dtp {

static std::optional<QString> readText(const QString& path) {
    QFile file(path);
    if (!file.open(QFile::ReadOnly | QFile::Text)) return std::nullopt;
    return QString::fromUtf8(file.readAll());
}

// override files for a theme, in the order they are applied
static QStringList platformStyleSheets([[maybe_unused]] const QString& themePath) {
#ifdef DTP_WINDOWS
    return {":/image/windows.qss", ":/image/windows_" + QFileInfo(themePath).completeBaseName() + ".qss"};
#else
    return {};
#endif
}

bool applyStyleSheet(QApplication& app, const QString& themePath) {
    const std::optional<QString> theme = readText(themePath);
    if (!theme) return false;

    QString styleSheet = *theme;
    for (const QString& path : platformStyleSheets(themePath)) {
        if (const std::optional<QString> overrides = readText(path)) styleSheet += "\n" + *overrides;
    }
    app.setStyleSheet(styleSheet);
    // QLineEdit family comes from the platform fixed font (ai/ui_standard.md); the qss sets only its size
    QApplication::setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont), "QLineEdit");
    return true;
}

QFont platformTableFont(QFont font) {
#ifdef DTP_WINDOWS
    // Windows draws a point at 96 dpi and macOS at 72, so the same size preference looks larger on Windows
    constexpr int reduction = 2;
    constexpr int minimumSize = 6;
    if (font.pointSize() > minimumSize) font.setPointSize((std::max)(font.pointSize() - reduction, minimumSize));
#endif
    return font;
}

}  // namespace dtp
