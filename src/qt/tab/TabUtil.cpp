#include "TabUtil.h"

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

}  // namespace dtp
