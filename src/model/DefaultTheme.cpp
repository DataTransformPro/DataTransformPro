#include "DefaultTheme.h"

#include "core/Preference.h"

namespace dtp {

// light - created if no themes found on file - which is an error
ThemePtr defaultTheme() {
    ThemePtr theme = std::make_shared<Theme>();
    theme->setId(DEFAULT_THEME_ID);
    theme->setName("Light");
    theme->setStyleSheet(":/image/light.qss");
    theme->setChartPen(QColor(50, 50, 50));

    theme->setColour(PREF_FIELD_COLOUR_INT, QColor("#a1a19b"));
    theme->setColour(PREF_FIELD_COLOUR_REAL, QColor("#a1a19b"));
    theme->setColour(PREF_FIELD_COLOUR_STRING, QColor("#ab2cab"));
    theme->setColour(PREF_FIELD_COLOUR_BOOL, QColor("#a1a19b"));
    theme->setColour(PREF_FIELD_COLOUR_CATEGORY, QColor("#a1a19b"));
    theme->setColour(PREF_FIELD_COLOUR_DATE, QColor("#a380d1"));
    theme->setColour(PREF_FIELD_COLOUR_ROWNUM, QColor("#89ab8e"));

    return theme;
}

}  // namespace dtp
