#include "TabUtil.h"

#include <QFontDatabase>

#include "core/Preference.h"
#include "qt/QtUtil.h"

namespace dtp {

/**
 * @param tab tab container
 * @param name title of tab
 * @return null if not found
 */
DataFrameTab* findTabByName(const QTabWidget* tab, const std::string& name) {
    if (!tab)
        return nullptr;
    for (int i = 0; i < tab->count(); i++) {
        DataFrameTab* df = dynamic_cast<DataFrameTab*>(tab->widget(i));
        if (df && df->name() == name) {
            return df;
        }
    }
    return nullptr;
}

/**
 * @param tab tab container
 * @param id unique id, often just tab name, but for reports its a different id
 * @return null if not found
 */
DataFrameTab* findTabById(const QTabWidget* tab, const Id& id) {
    if (!tab)
        return nullptr;
    for (int i = 0; i < tab->count(); i++) {
        DataFrameTab* df = dynamic_cast<DataFrameTab*>(tab->widget(i));
        if (df && df->id() == id) {
            return df;
        }
    }
    return nullptr;
}

void selectTabByName(QTabWidget* tab, const std::string& name) {
    if (DataFrameTab* df = findTabByName(tab, name)) tab->setCurrentWidget(df);
}

void selectTabById(QTabWidget* tab, const Id& id) {
    if (DataFrameTab* df = findTabById(tab, id)) tab->setCurrentWidget(df);
}

void applyFontPreferences(QWidget* page, const UserPreferenceListPtr& prefs) {
    if (page == nullptr) return;

    if (DataFrameTab* df = dynamic_cast<DataFrameTab*>(page)) {
        const QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        const QFont general = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
        df->applyFonts(preferenceFont(prefs, PREF_FIELD_FONT_COLUMN, PREF_FIELD_FONT_COLUMN_SIZE, fixed),
                       preferenceFont(prefs, PREF_FIELD_FONT_COLUMN_HEADER, PREF_FIELD_FONT_COLUMN_HEADER_SIZE, general));
        return;
    }

    const QString kind = page->property(TAB_KIND_PROPERTY).toString();
    if (kind == TAB_KIND_SCRIPT) {
        QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        fixed.setStyleHint(QFont::Monospace);  // stays fixed width if the preferred family isn't installed
        page->setFont(preferenceFont(prefs, PREF_FIELD_FONT_SCRIPT, PREF_FIELD_FONT_SCRIPT_SIZE, fixed));
    } else if (kind == TAB_KIND_REPORT) {
        page->setFont(preferenceFont(prefs, PREF_FIELD_FONT_REPORT, PREF_FIELD_FONT_REPORT_SIZE, QFontDatabase::systemFont(QFontDatabase::GeneralFont)));
    }
}

void applyFontPreferences(const QTabWidget* tab, const UserPreferenceListPtr& prefs) {
    if (!tab) return;
    for (int i = 0; i < tab->count(); i++) {
        applyFontPreferences(tab->widget(i), prefs);
    }
}

}  // namespace dtp
