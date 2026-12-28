#ifndef DIALOGRUNNERHELPER_H
#define DIALOGRUNNERHELPER_H
#include <QApplication>
#include <iostream>

#include "core/Preference.h"
#include "default/DefaultTheme.h"
#include "model/ApplicationConfiguration.h"
#include "qt/PlatformStyle.h"

namespace dtp {

// applies a stylesheet resource (e.g. ":/image/dark.qss") to the whole app; a missing one only warns
inline void loadStyleSheet(QApplication& app, const QString& resource) {
    if (!applyStyleSheet(app, resource)) std::cerr << "Failed to load stylesheet" << std::endl;
}

// applies the theme currently chosen in the application (~/.DataTransformPro), or the default theme if that one is missing
inline void loadCurrentTheme(QApplication& app) {
    const ApplicationConfigurationPtr config = ApplicationConfiguration::load();
    const UserPreferencePtr preference = config->globalPreferences()->preference(PREF_CAT_DISPLAY, PREF_FIELD_THEME);
    ThemePtr theme = preference != nullptr ? config->theme(preference->value()) : nullptr;
    if (theme == nullptr) theme = defaultTheme();
    loadStyleSheet(app, QString::fromStdString(theme->stylesheet()));
}

}  // namespace dtp

#endif
