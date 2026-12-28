#ifndef DTP_PLATFORMSTYLE_H
#define DTP_PLATFORMSTYLE_H
#include <QtCore/QString>
#include <QtGui/QFont>

class QApplication;

// Look and feel that differs per platform. Themes hold the shared (macOS) look; keep platform checks for
// widget styling here and in the platform qss files, not in the widgets.
namespace dtp {

// applies a theme stylesheet (path or resource, e.g. ":/image/dark.qss") to the whole app, followed by the
// platform's overrides: on Windows windows.qss, then windows_<theme>.qss (e.g. windows_dark.qss) if there is one.
// Returns false, and changes nothing, if the theme cannot be read
bool applyStyleSheet(QApplication& app, const QString& themePath);

// a table font set in the preferences, adjusted to the platform
QFont platformTableFont(QFont font);

}  // namespace dtp

#endif
