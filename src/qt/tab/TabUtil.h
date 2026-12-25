#ifndef DTP_TABUTIL_H
#define DTP_TABUTIL_H
#include "qt/DataFrameTab.h"

namespace dtp {

// dynamic property on report/script tab pages, so font preferences can tell them apart
constexpr const char* TAB_KIND_PROPERTY = "dtpTabKind";
inline constexpr std::string_view TAB_KIND_REPORT = "report";
inline constexpr std::string_view TAB_KIND_SCRIPT = "script";

DataFrameTab* findTabByName(const QTabWidget* tab, const std::string& name);

DataFrameTab* findTabById(const QTabWidget* tab, const Id& id);

void selectTabByName(QTabWidget* tab, const std::string& name);

void selectTabById(QTabWidget* tab, const Id& id);

// applies the font preferences to one tab page: a DataFrameTab, or a report/script page tagged with TAB_KIND_PROPERTY
void applyFontPreferences(QWidget* page, const UserPreferenceListPtr& prefs);

// applies the font preferences to every tab page
void applyFontPreferences(const QTabWidget* tab, const UserPreferenceListPtr& prefs);

}  // namespace dtp

#endif
